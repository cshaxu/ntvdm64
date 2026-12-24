#include "console_channel.h"
#include "grid.h"
#include "input.h"
#include "kvm/session/session_interface.h"
#include "lib/console-broker/console_interface.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

typedef struct {
    kvm_input_event event;
    BOOL window;
    HKL layout;
    DWORD controls;
} message;

struct source { frontend_session *session; BOOL window; volatile LONG64 id; };
enum operation { Attach, Drain, Release, ReturnConsole };

struct frontend_session {
    CRITICAL_SECTION lock; /* One pipe reader, including multi-request snapshots. */
    frontend_grid grid;
    frontend_video video;
    frontend_input input;
    HANDLE input_ready, original, input_handle;
    BOOL bound, snapshot, returned, inherited;
    char caption[CONSOLE_IO_TITLE_BYTES];
    DWORD holds;

    kvm_session *kvm;
    console_broker *broker;
    kvm_publisher publisher;
    lib_u32 sequence, width, height;
    BOOL graphics, dirty, frozen, caption_changed;
    volatile LONG window, fault, awaiting, ack_status;
    struct source source[2];
    SRWLOCK inbox, calls;
    message *queue;
    DWORD used, allocated;

    HANDLE thread, stop, wake, ack, control[2], invoke, done;
    enum operation action;
    const frontend_base_cancel *cancel;
    DWORD result;
};

#include "input.inc"
#include "grid.inc"

/* A leaf can call back while the owner is joining it or awaiting its ACK.
   It never acquires the screen lock or waits for the controller. */
static void failed(void *cookie,lib_u64 id,lib_status cause)
{
    frontend_session *s=((struct source *)cookie)->session;
    (void)id;(void)cause;
    InterlockedExchange(&s->fault,ERROR_IO_DEVICE);
    SetEvent(s->stop);
}

static lib_bool receive(void *cookie,const kvm_input_event *e)
{
    struct source *leaf=cookie;
    frontend_session *s=leaf->session;
    LONG64 id=InterlockedCompareExchange64(&leaf->id,e->source_identity,0);
    if(!e->source_identity || (id && (lib_u64)id!=e->source_identity))return LIB_TRUE;
    if(e->type==KVM_EVENT_ACK){
        if(s->awaiting!=1+leaf->window)return LIB_TRUE;
        InterlockedExchange(&s->ack_status,e->data.ack.status?ERROR_IO_DEVICE:0);
        return !!SetEvent(s->ack);
    }
    if(!leaf->window && s->window)return LIB_TRUE;
    AcquireSRWLockExclusive(&s->inbox);
    BOOL ok=s->used<MAXDWORD && !input_grow((void **)&s->queue,&s->allocated,s->used+1,sizeof(message));
    if(ok){
        BOOL key=leaf->window && e->type==KVM_EVENT_KEY;
        s->queue[s->used++]=(message){*e,leaf->window,key?GetKeyboardLayout(0):NULL,
            leaf->window && (key || e->type==KVM_EVENT_MOUSE)?input_native_controls():0};
    }
    ReleaseSRWLockExclusive(&s->inbox);
    if(ok && SetEvent(s->wake))return LIB_TRUE;
    failed(cookie,id,LIB_STATUS_IO_ERROR);
    return LIB_FALSE;
}

static DWORD publish(frontend_session *s)
{
    const kvm_window_frame *f=NULL;
    kvm_frame_output sink=kvm_publisher_output(&s->publisher);
    if(sink.capture(sink.context,1,grid_capture,s,&f))return ERROR_INVALID_DATA;
    if(!f)return 0;
    s->sequence=f->sequence;
    s->graphics=f->graphics!=NULL;
    s->width=f->graphics?f->graphics->width:8*f->text->text_columns;
    s->height=f->graphics?f->graphics->height:f->text->text_rows*f->text->font_height;
    if(s->bound && !s->input.attached){
        DWORD error=input_begin(s);
        if(error)return error;
    }
    s->dirty=TRUE;
    return SetEvent(s->wake)?0:GetLastError();
}

static DWORD window_info(frontend_session *s,const console_io_state *in,console_io_state *out)
{
    HWND hwnd=GetConsoleWindow();
    POINT point={in->x,in->y};
    RECT area;
    switch(in->mode){
    case CONSOLE_WINDOW_PRESENTATION_ONLY:out->left=TRUE;return 0;
    case CONSOLE_WINDOW_TEXT_FRAME_REQUIRED:out->left=s->window;return 0;
    case CONSOLE_WINDOW_ICONIC:out->left=IsIconic(hwnd);return 0;
    case CONSOLE_WINDOW_CLIENT_TO_SCREEN:
        if(!hwnd || !ClientToScreen(hwnd,&point))return ERROR_INVALID_WINDOW_HANDLE;
        out->left=point.x;out->top=point.y;return 0;
    case CONSOLE_WINDOW_CLIENT_RECT:
        if(!hwnd || !GetClientRect(hwnd,&area))return ERROR_INVALID_WINDOW_HANDLE;
        out->left=area.left;out->top=area.top;out->right=area.right;out->bottom=area.bottom;
        return 0;
    default:return ERROR_CALL_NOT_IMPLEMENTED;
    }
}

static DWORD metadata_op(frontend_session *s,const console_io_request *q,console_io_reply *r)
{
    char *text=(char *)r->data;
    DWORD n=q->state.count;
    SetLastError(0);
    switch(q->operation){
    case CONSOLE_IO_WINDOW_QUERY:return window_info(s,&q->state,&r->state);
    case CONSOLE_IO_WINDOW_MODAL:
        if(!n || n>(q->state.mode?MAXDWORD-s->holds:s->holds))return ERROR_INVALID_PARAMETER;
        s->holds=q->state.mode?s->holds+n:s->holds-n;
        break;
    case CONSOLE_IO_PUBLISH_TITLE_A:case CONSOLE_IO_SET_TITLE_A:{
        BOOL local=q->operation==CONSOLE_IO_SET_TITLE_A;
        if(local && !SetConsoleTitleA((char *)q->data))return GetLastError();
        strncpy_s(s->caption,sizeof s->caption,(char *)q->data,_TRUNCATE);
        s->inherited=!local;
        s->caption_changed=TRUE;
        break;
    }
    case CONSOLE_IO_GET_HANDOFF_TITLE_A:
        if(s->inherited)strcpy_s(text,sizeof s->caption,s->caption);
        else if(!GetConsoleTitleA(text,sizeof s->caption) && GetLastError())return GetLastError();
        text[sizeof s->caption-1]=0;
        r->bytes=1+(DWORD)strlen(text);return 0;
    case CONSOLE_IO_GET_TITLE_A:
        memset(text,0x55,n);
        r->state.count=GetConsoleTitleA(text,n);
        if(n && (!text[0] || r->state.count))r->bytes=min(n,1+r->state.count);
        return r->state.count?0:GetLastError();
    case CONSOLE_IO_KEYBOARD_LAYOUT:{
        typedef BOOL (WINAPI *layout_fn)(LPSTR);
        layout_fn query=(layout_fn)GetProcAddress(GetModuleHandleW(L"kernel32"),"GetConsoleKeyboardLayoutNameA");
        if(!query)return ERROR_CALL_NOT_IMPLEMENTED;
        if(!query(text))return GetLastError();
        r->bytes=KL_NAMELENGTH;return 0;
    }
    default:return ERROR_INVALID_FUNCTION;
    }
    return SetEvent(s->wake)?0:GetLastError();
}

static DWORD repaint(frontend_session *s)
{
    BOOL window=s->graphics || *kvm_session_get_selection(s->kvm)==KVM_SESSION_WINDOW;
    if(window!=s->window){
        DWORD error=input_reset(s);
        if(error)return error;
        if(window){
            if(kvm_session_create_window(s->kvm,"",s->holds!=0))return ERROR_IO_DEVICE;
            s->caption_changed=TRUE;
        }else{
            if(kvm_session_destroy_window(s->kvm))return ERROR_IO_DEVICE;
            s->source[1].id=0;
            InterlockedCompareExchange(&s->awaiting,0,2);
        }
        InterlockedExchange(&s->window,window);
        s->dirty=TRUE;
    }
    if(window && s->caption_changed){
        WCHAR wide[CONSOLE_IO_TITLE_BYTES];
        char utf8[3*CONSOLE_IO_TITLE_BYTES];
        if(!MultiByteToWideChar(CP_ACP,0,s->caption,-1,wide,ARRAYSIZE(wide)) ||
           !WideCharToMultiByte(CP_UTF8,0,wide,-1,utf8,sizeof utf8,NULL,NULL))return GetLastError();
        size_t end=min(strlen(utf8),127);
        while((utf8[end]&0xc0)==0x80)--end;
        utf8[end]=0;
        if(kvm_session_set_title(s->kvm,utf8))return ERROR_IO_DEVICE;
        s->caption_changed=FALSE;
    }
    if(s->frozen!=!!s->holds){
        s->frozen=!!s->holds;
        if(kvm_session_set_frozen(s->kvm,!!s->frozen))return ERROR_IO_DEVICE;
    }
    if(!s->dirty || !s->sequence)return 0;
    DWORD error=input_geometry(s,(WORD)s->width,(WORD)s->height,window);
    if(error)return error;
    s->dirty=FALSE;
    return kvm_session_publish_frame(s->kvm,s->sequence,!!window,!window)?ERROR_IO_DEVICE:0;
}

static DWORD handle(frontend_session *s,message *m)
{
    kvm_input_event *event=&m->event;
    if((lib_u64)s->source[m->window].id!=event->source_identity)return 0;
    /* Console keys accepted before the hotkey cutover still belong to the FIFO. */
    if(m->window!=s->window && (m->window || event->type!=KVM_EVENT_KEY))return 0;
    kvm_window_viewport viewport;
    lib_bool handled;
    switch(event->type){
    case KVM_EVENT_SOURCE_RETIRED:return 0;
    case KVM_EVENT_WINDOW_VIEWPORT_CHANGED:
        kvm_session_take_viewport(s->kvm,event->source_identity,&viewport);
        return 0;
    case KVM_EVENT_WINDOW_CLOSE:
        if(*kvm_session_get_selection(s->kvm)!=KVM_SESSION_WINDOW)return 0;
        event->type=KVM_EVENT_HOTKEY;
        strcpy_s((char *)event->data.hotkey.identifier,KVM_HOTKEY_IDENTIFIER_CAPACITY,KVM_TOGGLE_INTERFACE);
        /* fall through */
    case KVM_EVENT_HOTKEY:
        if(kvm_session_handle_hotkey(s->kvm,event,&handled))return ERROR_IO_DEVICE;
        return repaint(s);
    default:return input_event(s,event,m->window,m->layout,m->controls);
    }
}

static DWORD detach(frontend_session *s)
{
    if(!s->broker)return 0;
    DWORD error=s->fault?s->fault:grid_materialize(s);
    input_finish(s);
    s->bound=FALSE;
    lib_status status=console_broker_destroy(s->broker);
    s->broker=NULL;
    if(kvm_session_destroy_window(s->kvm))status=LIB_STATUS_IO_ERROR;
    if(kvm_session_destroy_console(s->kvm))status=LIB_STATUS_IO_ERROR;
    s->source[0].id=s->source[1].id=0;
    s->awaiting=0;
    InterlockedExchange(&s->window,0);
    if(!error)error=status?ERROR_IO_DEVICE:grid_restore(s,s->original);
    grid_dispose(s);
    s->grid=(frontend_grid){0};
    s->sequence=s->graphics=s->dirty=0;
    return error;
}

static DWORD attach(frontend_session *s)
{
    if(s->bound)return ERROR_BUSY;
    if(!s->broker){
        if(!s->grid.page){
            DWORD error=grid_init(s,s->original);
            if(error)return error;
        }
        if(kvm_session_create_console(s->kvm) ||
           console_broker_create(kvm_session_console(s->kvm),LIB_CONSOLE_RAW_EVENTS,&s->broker))return ERROR_IO_DEVICE;
        s->inherited=FALSE;
        s->caption_changed=TRUE;
        GetConsoleTitleA(s->caption,sizeof s->caption);
        s->caption[sizeof s->caption-1]=0;
        DWORD error=publish(s);
        if(error)return error;
    }
    DWORD error=s->graphics?0:input_begin(s);
    s->bound=!error;
    return error;
}

static DWORD command(frontend_session *s)
{
    if(s->action==ReturnConsole)s->returned=TRUE;
    if(s->action==Release || s->action==ReturnConsole)return detach(s);
    if(s->returned)return ERROR_INVALID_STATE;
    if(s->action==Attach)return attach(s);
    DWORD error=repaint(s);
    if(error || !s->sequence)return error;

    /* A cancelled caller can leave a reply in flight. Consume it before reusing the event. */
    const frontend_base_cancel *c=s->cancel;
    HANDLE waits[]={s->stop,s->ack,c?c->stop:NULL,c?c->worker:NULL};
    DWORD count=c?4:2;
    if(s->awaiting && WaitForMultipleObjects(count,waits,FALSE,INFINITE)!=1)return ERROR_OPERATION_ABORTED;
    ResetEvent(s->ack);
    InterlockedExchange(&s->awaiting,1+s->window);
    if(kvm_session_request_ack(s->kvm,s->window?KVM_SESSION_WINDOW:KVM_SESSION_CONSOLE)){
        s->awaiting=0;
        return ERROR_IO_DEVICE;
    }
    if(WaitForMultipleObjects(count,waits,FALSE,INFINITE)!=1)return ERROR_OPERATION_ABORTED;
    s->awaiting=0;
    return s->ack_status;
}

static DWORD WINAPI run_controller(void *context)
{
    frontend_session *s=context;
    HANDLE events[]={s->stop,s->invoke,s->wake,s->control[0],s->control[1]};
    message *spare=NULL;
    DWORD room=0,error=0;
    while(!error){
        DWORD signal=WaitForMultipleObjects(ARRAYSIZE(events),events,FALSE,INFINITE);
        if(signal==WAIT_FAILED){error=GetLastError();break;}
        if(!signal)break;
        EnterCriticalSection(&s->lock);
        if(signal==1){
            s->result=command(s);
            SetEvent(s->done);
        }else if(signal==2){
            AcquireSRWLockExclusive(&s->inbox);
            DWORD count=s->used,available=s->allocated;
            message *batch=s->queue;
            s->queue=spare;s->allocated=room;s->used=0;
            ReleaseSRWLockExclusive(&s->inbox);
            spare=batch;room=available;
            if(s->broker){
                for(DWORD i=0;i<count && !error;i++)error=handle(s,batch+i);
                if(!error)error=repaint(s);
            }
        }else if(s->broker)error=input_control(s,signal==4);
        LeaveCriticalSection(&s->lock);
    }
    free(spare);
    EnterCriticalSection(&s->lock);
    DWORD last=detach(s);
    LeaveCriticalSection(&s->lock);
    if(kvm_session_destroy(s->kvm))last=ERROR_IO_DEVICE;
    return error?error:s->fault?s->fault:last;
}

static DWORD request(frontend_session *s,enum operation op,const frontend_base_cancel *cancel)
{
    HANDLE waits[]={s->done,s->thread};
    AcquireSRWLockExclusive(&s->calls);
    s->action=op;s->cancel=cancel;
    SetEvent(s->invoke);
    DWORD result=WaitForMultipleObjects(2,waits,FALSE,INFINITE)?ERROR_OPERATION_ABORTED:s->result;
    s->cancel=NULL;
    ReleaseSRWLockExclusive(&s->calls);
    return result;
}
HANDLE frontend_session_ready(frontend_session *s){return s->input_ready;}
DWORD frontend_session_park(frontend_session *s){return request(s,Release,NULL);}
DWORD frontend_session_return_console(frontend_session *s){return request(s,ReturnConsole,NULL);}

static SRWLOCK handler_lock;
static frontend_session *current_session;
static BOOL WINAPI on_signal(DWORD code)
{
    if(code>CTRL_BREAK_EVENT)return FALSE;
    AcquireSRWLockShared(&handler_lock);
    BOOL ok=current_session && SetEvent(current_session->control[code]);
    ReleaseSRWLockShared(&handler_lock);
    return ok;
}

DWORD frontend_session_destroy(frontend_session *s)
{
    DWORD result=0;
    AcquireSRWLockExclusive(&handler_lock);
    if(current_session==s){
        current_session=NULL;
        SetConsoleCtrlHandler(on_signal,FALSE);
    }
    ReleaseSRWLockExclusive(&handler_lock);
    if(s->thread){
        SetEvent(s->stop);
        if(WaitForSingleObject(s->thread,INFINITE)!=WAIT_OBJECT_0)return GetLastError();
        if(!GetExitCodeThread(s->thread,&result))result=GetLastError();
    }else kvm_session_destroy(s->kvm);
    kvm_publisher_dispose(&s->publisher);
    input_dispose(s);
    frontend_video_dispose(&s->video);
    grid_dispose(s);
    HANDLE owned[]={s->stop,s->input_ready,s->invoke,s->wake,s->done,s->ack,s->control[0],
                    s->control[1],s->thread,s->input_handle,s->original};
    for(unsigned i=0;i<ARRAYSIZE(owned);i++)
        if(owned[i] && owned[i]!=INVALID_HANDLE_VALUE)CloseHandle(owned[i]);
    DeleteCriticalSection(&s->lock);
    free(s->queue);
    free(s);
    return result;
}

static DWORD start_controller(frontend_session *s)
{
    HANDLE *signals[]={&s->stop,&s->input_ready,&s->invoke,&s->wake,&s->done,&s->ack,&s->control[0],&s->control[1]};
    for(unsigned i=0;i<ARRAYSIZE(signals);i++){
        *signals[i]=CreateEventW(NULL,i<2,FALSE,NULL);
        if(!*signals[i])return GetLastError();
    }
    DWORD rights=GENERIC_READ|GENERIC_WRITE,share=FILE_SHARE_READ|FILE_SHARE_WRITE;
    s->input_handle=CreateFileW(L"CONIN$",rights,share,NULL,OPEN_EXISTING,0,NULL);
    s->original=CreateFileW(L"CONOUT$",rights,share,NULL,OPEN_EXISTING,0,NULL);
    DWORD error=grid_init(s,s->original);
    if(error)return error;
    s->source[0].session=s;
    s->source[1]=(struct source){s,TRUE};
    const lib_u8 chord=LIB_KEY_MODIFIER_CONTROL|LIB_KEY_MODIFIER_ALT;
    kvm_session_options config={
        .console={receive,s->source,failed,s->source,{{{'I',chord,KVM_TOGGLE_INTERFACE,LIB_TRUE}},1}},
        .window.component={receive,s->source+1,failed,s->source+1,{{
            {'I',chord,KVM_TOGGLE_INTERFACE,LIB_TRUE},{'F',chord,KVM_TOGGLE_FULLSCREEN,LIB_TRUE},
            {'M',chord,KVM_RELEASE_MOUSE,LIB_FALSE}},3}}
    };
    if(kvm_session_create(&config,&s->kvm) || kvm_session_bind_publisher(s->kvm,&s->publisher))
        return ERROR_NOT_ENOUGH_MEMORY;
    AcquireSRWLockExclusive(&handler_lock);
    if(current_session)error=ERROR_ALREADY_EXISTS;
    else if(!SetConsoleCtrlHandler(on_signal,TRUE))error=GetLastError();
    else current_session=s;
    ReleaseSRWLockExclusive(&handler_lock);
    if(error)return error;
    s->thread=CreateThread(NULL,0,run_controller,s,0,NULL);
    return s->thread?0:GetLastError();
}

DWORD frontend_session_create(frontend_session **out)
{
    frontend_session *s=calloc(1,sizeof(*s));
    if(!s)return ERROR_NOT_ENOUGH_MEMORY;
    if(kvm_publisher_initialize(&s->publisher)){free(s);return ERROR_NOT_ENOUGH_MEMORY;}
    InitializeCriticalSection(&s->lock);
    DWORD error=start_controller(s);
    if(error)frontend_session_destroy(s);
    else *out=s;
    return error;
}

#include "channel.inc"
