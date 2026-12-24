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
    HKL layout;
    DWORD controls;
} message;

enum operation { Idle, Attach, Drain, Release, ReturnConsole };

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
    const kvm_window_frame *frame; /* Latest publisher view, replaced under lock. */
    BOOL modal_changed, caption_changed;
    volatile LONG window, fault, awaiting, ack_status, controls;
    volatile LONG64 source[2];
    SRWLOCK inbox, calls;
    message *queue;
    DWORD used, allocated;

    HANDLE thread, stop, wake, ack, done;
    volatile LONG action;
    const frontend_base_cancel *cancel;
    DWORD result;
};

#include "input.inc"
static DWORD dos_snapshot(frontend_session *,console_io_reply *);
#include "grid.inc"

static DWORD dos_snapshot(frontend_session *s,console_io_reply *r)
{
    console_dos_snapshot *page=(void *)r->data;
    console_io_state *b=&r->state;
    frontend_grid *g=&s->grid;
    COORD n={80,ntvdm_console_return_height(grid_extent(g->view).Y)};
    *b=g->state;
    DWORD error=snapshot_fit(s->original,g->cells,b,g->view,n,(CHAR_INFO *)page->cells);
    if(error)return error;
    DWORD output;
    CONSOLE_FONT_INFO f;
    if(!GetConsoleMode(s->original,&output))return GetLastError();
    b->max_width=160;b->max_height=96;b->input=g->input_mode;b->character=output;
    b->count=GetConsoleCP();b->mode=GetConsoleOutputCP();b->pointer_x=!!s->window;
    b->pointer_y=GetCurrentConsoleFont(s->original,TRUE,&f)?GetConsoleFontSize(s->original,f.nFont).Y:16;
    for(int i=0;i<n.X*n.Y;i++){
        char bytes[4];
        int len=WideCharToMultiByte(b->mode,0,&page->cells[i].character,1,bytes,sizeof bytes,NULL,NULL);
        page->cells[i].character=len==1?(BYTE)bytes[0]:'?';
    }
    memset(page,0,offsetof(console_dos_snapshot,cells));
    page->hwnd=HandleToULong(GetConsoleWindow());
    typedef BOOL (WINAPI *layout_fn)(LPSTR);
    layout_fn query=(layout_fn)GetProcAddress(GetModuleHandleW(L"kernel32"),"GetConsoleKeyboardLayoutNameA");
    if(!query)page->layout_error=ERROR_CALL_NOT_IMPLEMENTED;
    else if(!query(page->layout))page->layout_error=GetLastError();
    r->bytes=(DWORD)DOS_SNAPSHOT_BYTES(n.Y);
    return 0;
}

/* A leaf can call back while the owner is joining it or awaiting its ACK.
   It never acquires the screen lock or waits for the controller. */
static void failed(void *cookie,lib_u64 id,lib_status cause)
{
    frontend_session *s=cookie;
    (void)id;(void)cause;
    InterlockedExchange(&s->fault,ERROR_IO_DEVICE);
    SetEvent(s->stop);
}

static lib_bool receive(void *cookie,const kvm_input_event *e)
{
    frontend_session *s=cookie;
    BOOL window=e->origin.source==KVM_INPUT_WINDOW;
    LONG64 id=InterlockedCompareExchange64(&s->source[window],e->origin.identity,0);
    if(!e->origin.identity || (id && (lib_u64)id!=e->origin.identity))return LIB_TRUE;
    if(e->type==KVM_EVENT_ACK){
        if(s->awaiting!=1+window)return LIB_TRUE;
        InterlockedExchange(&s->ack_status,e->data.ack.status?ERROR_IO_DEVICE:0);
        return !!SetEvent(s->ack);
    }
    if(e->type==KVM_EVENT_SOURCE_RETIRED || (!window && s->window))return LIB_TRUE;
    AcquireSRWLockExclusive(&s->inbox);
    BOOL wake=!s->used;
    BOOL ok=s->used<MAXDWORD && !input_grow((void **)&s->queue,&s->allocated,s->used+1,sizeof(message));
    if(ok){
        BOOL key=window && e->type==KVM_EVENT_KEY;
        s->queue[s->used++]=(message){*e,key?GetKeyboardLayout(0):NULL,
            window && (key || e->type==KVM_EVENT_MOUSE)?input_native_controls():0};
    }
    ReleaseSRWLockExclusive(&s->inbox);
    return ok && (!wake || SetEvent(s->wake));
}

static DWORD publish(frontend_session *s)
{
    const kvm_window_frame *f=NULL;
    kvm_frame_output sink=kvm_publisher_output(&s->publisher);
    if(sink.capture(sink.context,1,grid_capture,s,&f))return ERROR_INVALID_DATA;
    if(!f)return 0;
    s->frame=f;
    if(s->bound && !s->input.attached){
        DWORD error=input_begin(s);
        if(error)return error;
    }
    return SetEvent(s->wake)?0:GetLastError();
}

static DWORD metadata_op(frontend_session *s,const console_io_request *q,console_io_reply *r)
{
    char *text=(char *)r->data;
    DWORD n=q->state.count;
    SetLastError(0);
    switch(q->operation){
    case CONSOLE_IO_WINDOW_MODAL:
        if(!n || n>(q->state.mode?MAXDWORD-s->holds:s->holds))return ERROR_INVALID_PARAMETER;
        s->modal_changed=TRUE;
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
    default:return ERROR_INVALID_FUNCTION;
    }
    return !s->window || SetEvent(s->wake)?0:GetLastError();
}

static DWORD repaint(frontend_session *s)
{
    const kvm_window_frame *f=s->frame;
    BOOL window=kvm_session_route_for(*kvm_session_get_selection(s->kvm),
        KVM_SESSION_ACTIVE,f!=NULL,f && f->graphics).window_enabled;
    BOOL switching=window!=s->window;
    if(switching){
        DWORD error=input_reset(s);
        if(error)return error;
        if(!window){
            if(kvm_session_destroy_window(s->kvm))return ERROR_IO_DEVICE;
            s->source[1]=0;
            InterlockedCompareExchange(&s->awaiting,0,2);
        }
    }
    if(window && (switching || s->caption_changed)){
        WCHAR wide[CONSOLE_IO_TITLE_BYTES];
        char utf8[3*CONSOLE_IO_TITLE_BYTES];
        if(!MultiByteToWideChar(CP_ACP,0,s->caption,-1,wide,ARRAYSIZE(wide)) ||
           !WideCharToMultiByte(CP_UTF8,0,wide,-1,utf8,sizeof utf8,NULL,NULL))return GetLastError();
        size_t end=min(strlen(utf8),KVM_WINDOW_TITLE_CAPACITY-1);
        while((utf8[end]&0xc0)==0x80)--end;
        utf8[end]=0;
        if(switching){
            if(kvm_session_create_window(s->kvm,utf8,!!s->holds))return ERROR_IO_DEVICE;
        }else if(kvm_session_set_title(s->kvm,utf8))return ERROR_IO_DEVICE;
        s->caption_changed=FALSE;
    }
    if(switching){
        InterlockedExchange(&s->window,window);
        if(!SetEvent(s->input_ready))return GetLastError();
    }
    if(window && !switching && s->modal_changed && kvm_session_set_frozen(s->kvm,!!s->holds))return ERROR_IO_DEVICE;
    s->modal_changed=FALSE;
    if(!f)return 0;
    DWORD error=input_frame(s,window);
    if(error)return error;
    return kvm_session_publish_frame(s->kvm,(kvm_frame_publication){f->sequence,f->graphics!=NULL,!window})?ERROR_IO_DEVICE:0;
}

static DWORD handle(frontend_session *s,message *m)
{
    kvm_input_event *event=&m->event;
    BOOL window=event->origin.source==KVM_INPUT_WINDOW;
    if((lib_u64)s->source[window]!=event->origin.identity)return 0;
    /* Console keys accepted before the hotkey cutover still belong to the FIFO. */
    if(window!=s->window && (window || event->type!=KVM_EVENT_KEY))return 0;
    lib_bool handled;
    switch(event->type){
    case KVM_EVENT_WINDOW_VIEWPORT_CHANGED:
        kvm_session_take_viewport(s->kvm,event->origin.identity,&(kvm_window_viewport){0});
        return 0;
    case KVM_EVENT_WINDOW_CLOSE:
        if(*kvm_session_get_selection(s->kvm)!=KVM_SESSION_WINDOW)return 0;
        event->type=KVM_EVENT_HOTKEY;
        strcpy_s((char *)event->data.hotkey.identifier,KVM_HOTKEY_IDENTIFIER_CAPACITY,KVM_TOGGLE_INTERFACE);
        /* fall through */
    case KVM_EVENT_HOTKEY:
        if(kvm_session_handle_hotkey(s->kvm,event,&handled))return ERROR_IO_DEVICE;
        return repaint(s);
    default:return input_event(s,event,window,m->layout,m->controls);
    }
}

static DWORD detach(frontend_session *s)
{
    if(!s->broker)return 0;
    DWORD error=s->fault;
    input_finish(s);
    s->bound=FALSE;
    lib_status status=console_broker_destroy(s->broker);
    s->broker=NULL;
    if(kvm_session_destroy_window(s->kvm))status=LIB_STATUS_IO_ERROR;
    if(kvm_session_destroy_console(s->kvm))status=LIB_STATUS_IO_ERROR;
    s->source[0]=s->source[1]=0;
    s->awaiting=0;
    InterlockedExchange(&s->window,0);
    if(!error)error=status?ERROR_IO_DEVICE:grid_restore(s,s->original);
    grid_dispose(s);
    frontend_video_dispose(&s->video);
    s->frame=NULL;
    return error;
}

static DWORD attach(frontend_session *s)
{
    if(s->bound)return ERROR_BUSY;
    if(!s->broker){
        DWORD error=grid_init(s,s->original);
        if(error)return error;
        if(kvm_session_create_console(s->kvm) ||
           console_broker_create(kvm_session_console(s->kvm),LIB_CONSOLE_RAW_EVENTS,&s->broker))return ERROR_IO_DEVICE;
        s->inherited=FALSE;
        GetConsoleTitleA(s->caption,sizeof s->caption);
        s->caption[sizeof s->caption-1]=0;
        error=publish(s);
        if(error)return error;
    }
    DWORD error=s->frame && s->frame->graphics?0:input_begin(s);
    s->bound=!error;
    return error;
}

static DWORD command(frontend_session *s,enum operation action)
{
    if(action==ReturnConsole)s->returned=TRUE;
    if(action==Release || action==ReturnConsole)return detach(s);
    if(s->returned)return ERROR_INVALID_STATE;
    if(action==Attach)return attach(s);
    DWORD error=repaint(s);
    if(error || !s->frame)return error;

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
    HANDLE events[]={s->stop,s->wake};
    message *spare=NULL;
    DWORD room=0,error=0;
    while(!error){
        DWORD signal=WaitForMultipleObjects(ARRAYSIZE(events),events,FALSE,INFINITE);
        if(signal==WAIT_FAILED){error=GetLastError();break;}
        if(!signal)break;
        EnterCriticalSection(&s->lock);
        enum operation action=InterlockedExchange(&s->action,Idle);
        if(action){
            s->result=command(s,action);
            SetEvent(s->done);
        }
        AcquireSRWLockExclusive(&s->inbox);
        DWORD count=s->used,available=s->allocated;
        message *batch=s->queue;
        s->queue=spare;s->allocated=room;s->used=0;
        ReleaseSRWLockExclusive(&s->inbox);
        spare=batch;room=available;
        LONG controls=InterlockedExchange(&s->controls,0);
        if(s->broker){
            for(DWORD i=0;i<count && !error;i++)error=handle(s,batch+i);
            if(!error && action!=Drain)error=repaint(s);
            if(!error && (controls&1))error=input_control(s,FALSE);
            if(!error && (controls&2))error=input_control(s,TRUE);
        }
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
    /* A lease return may race a reader barrier. Only one caller lends its cancel handles. */
    s->cancel=cancel;
    InterlockedExchange(&s->action,op);
    SetEvent(s->wake);
    DWORD result=WaitForMultipleObjects(2,waits,FALSE,INFINITE)?ERROR_OPERATION_ABORTED:s->result;
    s->cancel=NULL;
    ReleaseSRWLockExclusive(&s->calls);
    return result;
}
HANDLE frontend_session_ready(frontend_session *s){return s->input_ready;}
DWORD frontend_session_retire(frontend_session *s,BOOL park){return request(s,park?Release:ReturnConsole,NULL);}

static SRWLOCK handler_lock;
static frontend_session *current_session;
static BOOL WINAPI on_signal(DWORD code)
{
    if(code>CTRL_BREAK_EVENT)return FALSE;
    AcquireSRWLockShared(&handler_lock);
    if(current_session)InterlockedOr(&current_session->controls,1L<<code);
    BOOL ok=current_session && SetEvent(current_session->wake);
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
    HANDLE owned[]={s->stop,s->input_ready,s->wake,s->done,s->ack,s->thread,s->input_handle,s->original};
    for(unsigned i=0;i<ARRAYSIZE(owned);i++)
        if(owned[i] && owned[i]!=INVALID_HANDLE_VALUE)CloseHandle(owned[i]);
    DeleteCriticalSection(&s->lock);
    free(s->queue);
    free(s);
    return result;
}

static DWORD start_controller(frontend_session *s)
{
    HANDLE *signals[]={&s->stop,&s->input_ready,&s->wake,&s->done,&s->ack};
    for(unsigned i=0;i<ARRAYSIZE(signals);i++){
        *signals[i]=CreateEventW(NULL,i<2,FALSE,NULL);
        if(!*signals[i])return GetLastError();
    }
    DWORD rights=GENERIC_READ|GENERIC_WRITE,share=FILE_SHARE_READ|FILE_SHARE_WRITE;
    s->input_handle=CreateFileW(L"CONIN$",rights,share,NULL,OPEN_EXISTING,0,NULL);
    s->original=CreateFileW(L"CONOUT$",rights,share,NULL,OPEN_EXISTING,0,NULL);
    if(s->input_handle==INVALID_HANDLE_VALUE || s->original==INVALID_HANDLE_VALUE)return ERROR_INVALID_HANDLE;
    DWORD error=0;
    const lib_u8 chord=LIB_KEY_MODIFIER_CONTROL|LIB_KEY_MODIFIER_ALT;
    kvm_session_options config={
        .delivery={receive,s,failed,s},
        .console={{{{'I',chord,KVM_TOGGLE_INTERFACE,LIB_TRUE}},1}},
        .window.component={{{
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
