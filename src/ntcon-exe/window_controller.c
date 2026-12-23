#include "window_controller.h"
#include <stdlib.h>
#include <string.h>

typedef frontend_window_controller controller;
struct frontend_window_controller {
    frontend_window_callbacks cb;
    frontend_window_input_queue queue;
    kvm_frame_exchange *frames;
    kvm_window *view;
    HANDLE wake, ack;
    volatile LONG fault, requests, retired;
    frontend_display_mode mode;
    DWORD holds;
    enum { EMPTY_FRAME, TEXT_FRAME, GRAPHICS_FRAME } frame;
    enum { UNKNOWN_ROUTE, CONSOLE_ROUTE, TEXT_ROUTE, GRAPHICS_ROUTE } route;
    BOOL dirty, fullscreen;
    char title[KVM_WINDOW_TITLE_CAPACITY];
};
enum { TO_CONSOLE=1, RELEASE_MOUSE=2, TOGGLE_FULLSCREEN=4 };

static DWORD result(lib_status s)
{
    switch(s) {
    case LIB_STATUS_OK: return 0;
    case LIB_STATUS_NO_MEMORY: return ERROR_NOT_ENOUGH_MEMORY;
    case LIB_STATUS_UNSUPPORTED: return ERROR_NOT_SUPPORTED;
    case LIB_STATUS_INVALID_ARGUMENT: return ERROR_INVALID_PARAMETER;
    default: return ERROR_IO_DEVICE;
    }
}
static DWORD fault(controller *c,DWORD error)
{
    InterlockedCompareExchange(&c->fault,error ? error : ERROR_GEN_FAILURE,0);
    SetEvent(c->wake);
    SetEvent(c->ack);
    return c->fault;
}
static void failed(void *ctx,lib_u64 id,lib_status s)
{ (void)id; fault(ctx,result(s)); }
static lib_bool receive(void *ctx,const kvm_input_event *e)
{
    controller *c=ctx;
    BOOL notify=TRUE;
    /* The guest owns its grid. Scale changes never resize the guest. */
    if(e->type==KVM_EVENT_WINDOW_VIEWPORT_CHANGED) return LIB_TRUE;
    if(e->type==KVM_EVENT_WINDOW_ACK) return SetEvent(c->ack)!=0;
    if(e->type==KVM_EVENT_WINDOW_CLOSE || e->type==KVM_EVENT_HOTKEY) {
        const char *key=e->type==KVM_EVENT_HOTKEY ? (const char *)e->data.hotkey.identifier : "console";
        if(!strcmp(key,"fullscreen")) InterlockedXor(&c->requests,TOGGLE_FULLSCREEN);
        else InterlockedOr(&c->requests,!strcmp(key,"release-mouse") ? RELEASE_MOUSE : TO_CONSOLE);
    } else {
        if(e->type==KVM_EVENT_SOURCE_RETIRED) {
            InterlockedExchange(&c->retired,TRUE);
            SetEvent(c->ack);
        }
        if(!frontend_window_input_queue_push(&c->queue,e,&notify)) goto fail;
    }
    if(!notify || SetEvent(c->wake)) return LIB_TRUE;
fail:
    fault(c,GetLastError());
    return LIB_FALSE;
}
static DWORD drain(controller *c)
{
    frontend_window_input in;
    while(frontend_window_input_queue_pop(&c->queue,&in))
        if(!c->cb.input(c->cb.context,&in)) return ERROR_IO_DEVICE;
    return GetLastError()==ERROR_NO_DATA ? 0 : GetLastError();
}
/* One in-flight request. An unnumbered late ACK can never be reused. */
static DWORD barrier(controller *c,lib_status status)
{
    if(c->fault) return c->fault;
    if(status==LIB_STATUS_OK) status=kvm_window_request_ack(c->view);
    if(status!=LIB_STATUS_OK) return fault(c,result(status));
    DWORD wait=WaitForSingleObject(c->ack,10000);
    if(wait!=WAIT_OBJECT_0) return fault(c,wait==WAIT_TIMEOUT ? ERROR_TIMEOUT : GetLastError());
    return c->retired ? fault(c,ERROR_OPERATION_ABORTED) : c->fault;
}
DWORD frontend_window_modal(controller *c,BOOL acquire,DWORD n)
{
    if(!c || !n || (!acquire && n>c->holds)) return ERROR_INVALID_PARAMETER;
    if(acquire && MAXDWORD-c->holds<n) return ERROR_ARITHMETIC_OVERFLOW;
    DWORD next=acquire ? c->holds+n : c->holds-n;
    if(c->view && (next==0)!=(c->holds==0)) {
        DWORD error=barrier(c,kvm_window_set_frozen(c->view,next!=0));
        if(error) return error;
    }
    c->holds=next;
    return 0;
}
DWORD frontend_window_suspend_input(controller *c,BOOL pause)
{
    if(!c) return ERROR_INVALID_PARAMETER;
    if(c->queue.suspended==pause) return 0;
    if(!pause && c->view) {
        DWORD error=barrier(c,LIB_STATUS_OK);
        if(error) return error;
    }
    lib_u64 id=frontend_window_input_queue_suspend(&c->queue,pause);
    if(!pause) return 0;
    DWORD error=drain(c);
    if(error || !id) return error;
    frontend_window_input reset={.event={.source_identity=id,.type=KVM_EVENT_INPUT_RESET}};
    return c->cb.input(c->cb.context,&reset) ? 0 : ERROR_IO_DEVICE;
}
static DWORD route(controller *c)
{
    BOOL graphics=c->frame==GRAPHICS_FRAME;
    int next=!c->view ? CONSOLE_ROUTE : graphics ? GRAPHICS_ROUTE : TEXT_ROUTE;
    if(next==c->route) return 0;
    DWORD error=c->cb.route(c->cb.context,c->view!=NULL,graphics);
    if(!error) c->route=next;
    return error;
}
static DWORD close_view(controller *c)
{
    if(!c->view) return route(c);
    DWORD error=result(kvm_window_destroy(c->view));
    c->view=NULL;
    /* Destroy joined the producer. No old hotkey or ACK crosses this boundary. */
    c->requests=c->retired=0;
    c->fullscreen=FALSE;
    ResetEvent(c->ack);
    DWORD input=drain(c), restore=route(c);
    return error ? error : input ? input : restore;
}
static DWORD update(controller *c)
{
    if(c->frame!=GRAPHICS_FRAME && (c->mode==FRONTEND_DISPLAY_CONSOLE || (!c->view && c->frame==EMPTY_FRAME)))
        return close_view(c);
    if(!c->view) {
        const lib_u8 chord=BASE_KEY_MODIFIER_CONTROL|BASE_KEY_MODIFIER_ALT;
        kvm_window_options options={
            .component={c,receive,c,failed,{{
                {'I',chord,"console",LIB_TRUE},{'F',chord,"fullscreen",LIB_TRUE},
                {'M',chord,"release-mouse",LIB_FALSE}},3}},
            .initial_title=c->title,.initial_frozen=c->holds!=0
        };
        DWORD error=result(kvm_window_create(&options,&c->view));
        if(error) return error;
        c->dirty=TRUE;
    }
    DWORD error=route(c);
    if(error || !c->dirty) return error;
    error=result(kvm_window_publish_frame(c->view,c->frames));
    if(!error) c->dirty=FALSE;
    return error;
}
DWORD frontend_window_poll(controller *c)
{
    if(!c) return ERROR_INVALID_PARAMETER;
    if(!ResetEvent(c->wake)) return GetLastError();
    LONG flags=InterlockedExchange(&c->requests,0);
    if(c->fault) return c->fault;
    DWORD error=drain(c);
    if(!error && c->view && (flags&RELEASE_MOUSE)) error=result(kvm_window_release_mouse(c->view));
    if(error) return error;
    if(c->view && (flags&TOGGLE_FULLSCREEN)) {
        error=result(kvm_window_set_fullscreen(c->view,!c->fullscreen));
        if(error) return error;
        c->fullscreen=!c->fullscreen;
    }
    if(flags&TO_CONSOLE) c->mode=FRONTEND_DISPLAY_CONSOLE;
    return update(c);
}
DWORD frontend_window_select(controller *c,frontend_display_mode mode)
{
    if(mode!=FRONTEND_DISPLAY_CONSOLE && mode!=FRONTEND_DISPLAY_WINDOW) return ERROR_INVALID_PARAMETER;
    DWORD error=frontend_window_poll(c);
    if(error) return error;
    c->mode=mode;
    return update(c);
}
DWORD frontend_window_set_title(controller *c,const char *acp)
{
    WCHAR wide[KVM_WINDOW_TITLE_CAPACITY];
    char bytes[3*KVM_WINDOW_TITLE_CAPACITY];
    if(!c || !acp || strlen(acp)>=sizeof c->title) return ERROR_INVALID_PARAMETER;
    if(!MultiByteToWideChar(CP_ACP,0,acp,-1,wide,ARRAYSIZE(wide))) return GetLastError();
    int n=WideCharToMultiByte(CP_UTF8,0,wide,-1,bytes,sizeof bytes,NULL,NULL);
    if(!n) return GetLastError();
    if(n>(int)sizeof c->title) {
        n=sizeof c->title-1;
        while((bytes[n]&0xc0)==0x80) --n;
        bytes[n]=0;
    }
    if(c->view && strcmp(c->title,bytes)) {
        DWORD error=result(kvm_window_set_title(c->view,bytes));
        if(error) return error;
    }
    strcpy_s(c->title,sizeof c->title,bytes);
    return 0;
}
DWORD frontend_window_create(controller **out,const frontend_window_callbacks *cb,const char *title)
{
    if(!out) return ERROR_INVALID_PARAMETER;
    *out=NULL;
    if(!cb || !cb->input || !cb->route) return ERROR_INVALID_PARAMETER;
    controller *c=calloc(1,sizeof *c);
    if(!c) return ERROR_NOT_ENOUGH_MEMORY;
    c->cb=*cb;
    DWORD error=frontend_window_set_title(c,title);
    if(!error && (!(c->wake=CreateEventW(NULL,TRUE,FALSE,NULL)) ||
        !(c->ack=CreateEventW(NULL,FALSE,FALSE,NULL)))) error=GetLastError();
    if(!error) error=result(kvm_frame_exchange_create(sizeof(kvm_window_frame_storage),kvm_window_frame_retire,&c->frames));
    if(!error) *out=c;
    else {
        if(c->ack) CloseHandle(c->ack);
        if(c->wake) CloseHandle(c->wake);
        free(c);
    }
    return error;
}
DWORD frontend_window_destroy(controller *c)
{
    if(!c) return 0;
    DWORD error=close_view(c);
    kvm_frame_exchange_destroy(c->frames);
    if(!CloseHandle(c->ack) && !error) error=GetLastError();
    if(!CloseHandle(c->wake) && !error) error=GetLastError();
    free(c);
    return error;
}
DWORD frontend_window_present(controller *c,BOOL graphics)
{
    kvm_window_frame_storage *slot=frontend_window_writer(c);
    if(!slot) return ERROR_INVALID_PARAMETER;
    if((graphics && !slot->frame.graphics) || kvm_window_frame_commit(c->frames)!=LIB_STATUS_OK) return ERROR_INVALID_DATA;
    c->frame=graphics ? GRAPHICS_FRAME : TEXT_FRAME;
    c->dirty=TRUE;
    return frontend_window_poll(c);
}
DWORD frontend_window_clear(controller *c)
{
    if(!c) return ERROR_INVALID_PARAMETER;
    kvm_frame_exchange_invalidate(c->frames);
    c->frame=EMPTY_FRAME;
    c->dirty=FALSE;
    return frontend_window_poll(c);
}
kvm_window_frame_storage *frontend_window_writer(controller *c) { return c ? kvm_frame_exchange_writer(c->frames) : NULL; }
HANDLE frontend_window_wake(controller *c) { return c ? c->wake : NULL; }
BOOL frontend_window_visible(const controller *c) { return c && c->view; }
BOOL frontend_window_graphics_visible(const controller *c) { return frontend_window_visible(c) && c->frame==GRAPHICS_FRAME; }
frontend_display_mode frontend_window_mode(const controller *c) { return c ? c->mode : FRONTEND_DISPLAY_CONSOLE; }
