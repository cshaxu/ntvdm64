#include "common/codec/oem_row_interface.h"
#include "console_channel.h"
#include "grid.h"
#include "input.h"
#include "kvm/session/session_interface.h"
#include "lib/console-broker/console_interface.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

typedef struct {
    kvm_types_input_event event;
    HKL layout;
    DWORD controls;
} ntcon_exe_message;

enum ntcon_exe_operation { NTCON_EXE_STATE_IDLE, NTCON_EXE_STATE_ATTACH, NTCON_EXE_STATE_DRAIN, NTCON_EXE_STATE_RELEASE, NTCON_EXE_STATE_RETURN_CONSOLE };
enum { NTCON_EXE_STATE_DISPLAY=1, NTCON_EXE_STATE_CAPTION=2, NTCON_EXE_STATE_MODAL=4 };

struct ntcon_exe_frontend_session {
    CRITICAL_SECTION lock; /* One pipe reader, including multi-request snapshots. */
    ntcon_exe_frontend_grid grid;
    compat_console_frontend_video video;
    ntcon_exe_frontend_input input;
    HANDLE input_ready, original, input_handle;
    BOOL bound, snapshot, returned, inherited;
    char caption[COMPAT_CONSOLE_IO_TITLE_BYTES];
    DWORD holds;

    kvm_session *kvm;
    lib_console_broker *broker;
    kvm_base_publisher publisher;
    const kvm_types_window_frame *frame; /* Latest publisher view, replaced under lock. */
    unsigned changes;
    volatile LONG window, fault, awaiting, ack_status, controls;
    volatile LONG64 source[2];
    SRWLOCK inbox, calls;
    ntcon_exe_message *queue;
    DWORD used, allocated;

    HANDLE thread, stop, wake, ack, done;
    volatile LONG action;
    const frontend_base_cancel *cancel;
    DWORD result;
};

#include "input.inc"
static DWORD ntcon_exe_dos_snapshot(ntcon_exe_frontend_session *,compat_console_io_reply *);
#include "grid.inc"

static DWORD ntcon_exe_dos_snapshot(ntcon_exe_frontend_session *s,compat_console_io_reply *r)
{
    compat_console_dos_snapshot *page=(void *)r->data;
    compat_console_io_state *b=&r->state;
    ntcon_exe_frontend_grid *g=&s->grid;
    COORD n={80,compat_console_return_height(ntcon_exe_grid_extent(g->view).Y)};
    *b=g->state;
    DWORD error=ntcon_exe_snapshot_fit(s->original,g->cells,b,g->view,n,(CHAR_INFO *)page->cells);
    if(error)return error;
    DWORD output;
    CONSOLE_FONT_INFO f;
    if(!GetConsoleMode(s->original,&output))return GetLastError();
    b->max_width=160;b->max_height=96;b->input=g->input_mode;b->character=output;
    b->count=GetConsoleCP();b->mode=GetConsoleOutputCP();b->pointer_x=!!s->window;
    b->pointer_y=GetCurrentConsoleFont(s->original,TRUE,&f)?GetConsoleFontSize(s->original,f.nFont).Y:16;
    for(int i=0;i<n.X*n.Y;i+=n.X)
        common_codec_console_encode_oem_row(b->mode,(const CHAR_INFO *)&page->cells[i],n.X,&page->cells[i]);
    memset(page,0,offsetof(compat_console_dos_snapshot,cells));
    page->hwnd=HandleToULong(GetConsoleWindow());
    typedef BOOL (WINAPI *ntcon_exe_layout_fn)(LPSTR);
    ntcon_exe_layout_fn query=(ntcon_exe_layout_fn)GetProcAddress(GetModuleHandleW(L"kernel32"),"GetConsoleKeyboardLayoutNameA");
    if(!query)page->layout_error=ERROR_CALL_NOT_IMPLEMENTED;
    else if(!query(page->layout))page->layout_error=GetLastError();
    r->bytes=(DWORD)COMPAT_CONSOLE_DOS_SNAPSHOT_BYTES(n.Y);
    return 0;
}

/* A leaf can call back while the owner is joining it or awaiting its ACK.
   It never acquires the screen lock or waits for the controller. */
static void ntcon_exe_failed(void *cookie,lib_u64 id,lib_status cause)
{
    ntcon_exe_frontend_session *s=cookie;
    (void)id;(void)cause;
    InterlockedExchange(&s->fault,ERROR_IO_DEVICE);
    SetEvent(s->stop);
}

static lib_bool ntcon_exe_receive(void *cookie,const kvm_types_input_event *e)
{
    ntcon_exe_frontend_session *s=cookie;
    BOOL window=e->origin.source==KVM_TYPES_INPUT_WINDOW;
    LONG64 id=InterlockedCompareExchange64(&s->source[window],e->origin.identity,0);
    if(!e->origin.identity || (id && (lib_u64)id!=e->origin.identity))return LIB_TRUE;
    if(e->type==KVM_TYPES_EVENT_ACK){
        if(s->awaiting!=1+window)return LIB_TRUE;
        InterlockedExchange(&s->ack_status,e->data.ack.status?ERROR_IO_DEVICE:0);
        return !!SetEvent(s->ack);
    }
    if(e->type==KVM_TYPES_EVENT_SOURCE_RETIRED || (!window && s->window))return LIB_TRUE;
    AcquireSRWLockExclusive(&s->inbox);
    BOOL wake=!s->used;
    BOOL ok=s->used<MAXDWORD && !ntcon_exe_input_grow((void **)&s->queue,&s->allocated,s->used+1,sizeof(ntcon_exe_message));
    if(ok){
        BOOL key=window && e->type==KVM_TYPES_EVENT_KEY;
        s->queue[s->used++]=(ntcon_exe_message){*e,key?GetKeyboardLayout(0):NULL,
            window && (key || e->type==KVM_TYPES_EVENT_MOUSE)?ntcon_exe_input_native_controls():0};
    }
    ReleaseSRWLockExclusive(&s->inbox);
    return ok && (!wake || SetEvent(s->wake));
}

static DWORD ntcon_exe_publish(ntcon_exe_frontend_session *s)
{
    const kvm_types_window_frame *f=NULL;
    kvm_types_frame_output sink=kvm_base_publisher_output(&s->publisher);
    if(sink.capture(sink.context,1,ntcon_exe_grid_capture,s,&f))return ERROR_INVALID_DATA;
    if(!f)return 0;
    s->frame=f;
    s->changes|=NTCON_EXE_STATE_DISPLAY;
    if(!s->bound)return 0; /* Initial attach presents synchronously. */
    DWORD error=s->input.attached?0:ntcon_exe_input_begin(s);
    return error?error:SetEvent(s->wake)?0:GetLastError();
}

static DWORD ntcon_exe_metadata_op(ntcon_exe_frontend_session *s,const compat_console_io_request *q,compat_console_io_reply *r)
{
    char *text=(char *)r->data;
    DWORD n=q->state.count;
    SetLastError(0);
    switch(q->operation){
    case COMPAT_CONSOLE_IO_WINDOW_MODAL:
        if(!n || n>(q->state.mode?MAXDWORD-s->holds:s->holds))return ERROR_INVALID_PARAMETER;
        if(s->window)s->changes|=NTCON_EXE_STATE_MODAL;
        s->holds=q->state.mode?s->holds+n:s->holds-n;
        break;
    case COMPAT_CONSOLE_IO_PUBLISH_TITLE_A:case COMPAT_CONSOLE_IO_SET_TITLE_A:{
        BOOL local=q->operation==COMPAT_CONSOLE_IO_SET_TITLE_A;
        if(local && !SetConsoleTitleA((char *)q->data))return GetLastError();
        strncpy_s(s->caption,sizeof s->caption,(char *)q->data,_TRUNCATE);
        s->inherited=!local;
        if(s->window)s->changes|=NTCON_EXE_STATE_CAPTION;
        break;
    }
    case COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A:
        if(s->inherited)strcpy_s(text,sizeof s->caption,s->caption);
        else if(!GetConsoleTitleA(text,sizeof s->caption) && GetLastError())return GetLastError();
        text[sizeof s->caption-1]=0;
        r->bytes=1+(DWORD)strlen(text);return 0;
    case COMPAT_CONSOLE_IO_GET_TITLE_A:
        memset(text,0x55,n);
        r->state.count=GetConsoleTitleA(text,n);
        if(n && (!text[0] || r->state.count))r->bytes=min(n,1+r->state.count);
        return r->state.count?0:GetLastError();
    default:return ERROR_INVALID_FUNCTION;
    }
    return !s->window || SetEvent(s->wake)?0:GetLastError();
}

static DWORD ntcon_exe_present(ntcon_exe_frontend_session *s)
{
    const kvm_types_window_frame *f=s->frame;
    if(!f || !s->changes)return 0;
    kvm_session_route route=kvm_session_route_for(*kvm_session_get_selection(s->kvm),
        KVM_SESSION_ACTIVE,TRUE,f->graphics!=NULL);
    BOOL window=route.window_enabled, switching=window!=s->window;
    DWORD error=switching?ntcon_exe_input_reset(s):0;
    if(error)return error;
    kvm_session_surface_action action;
    for(;;){
        lib_console *console=kvm_session_console(s->kvm);
        action=kvm_session_next_action(route,TRUE,!!s->window,console!=NULL,s->broker!=NULL);
        if(action==KVM_SESSION_SURFACE_DETACH_CONSOLE){
            lib_status status=lib_console_broker_destroy(s->broker);
            s->broker=NULL;
            if(status)return ERROR_IO_DEVICE;
        }else if(action==KVM_SESSION_SURFACE_DESTROY_CONSOLE){
            if(kvm_session_destroy_console(s->kvm))return ERROR_IO_DEVICE;
            s->source[0]=0;
            InterlockedCompareExchange(&s->awaiting,0,1);
        }else if(action==KVM_SESSION_SURFACE_CREATE_CONSOLE){
            if(kvm_session_create_console(s->kvm))return ERROR_IO_DEVICE;
        }else if(action==KVM_SESSION_SURFACE_ATTACH_CONSOLE){
            if(lib_console_broker_create(console,LIB_CONSOLE_RAW_EVENTS,&s->broker))return ERROR_IO_DEVICE;
        }else break;
    }
    if(action==KVM_SESSION_SURFACE_DESTROY_WINDOW){
        if(kvm_session_destroy_window(s->kvm))return ERROR_IO_DEVICE;
        s->source[1]=0;
        InterlockedCompareExchange(&s->awaiting,0,2);
    }
    if(window && (switching || (s->changes&NTCON_EXE_STATE_CAPTION))){
        WCHAR wide[COMPAT_CONSOLE_IO_TITLE_BYTES];
        char utf8[3*COMPAT_CONSOLE_IO_TITLE_BYTES];
        if(!MultiByteToWideChar(CP_ACP,0,s->caption,-1,wide,ARRAYSIZE(wide)) ||
           !WideCharToMultiByte(CP_UTF8,0,wide,-1,utf8,sizeof utf8,NULL,NULL))return GetLastError();
        size_t end=min(strlen(utf8),KVM_WINDOW_TITLE_CAPACITY-1);
        while((utf8[end]&0xc0)==0x80)--end;
        utf8[end]=0;
        if(switching?kvm_session_create_window(s->kvm,utf8,!!s->holds):
                     kvm_session_set_title(s->kvm,utf8))return ERROR_IO_DEVICE;
    }
    if(switching){
        InterlockedExchange(&s->window,window);
        if(!SetEvent(s->input_ready))return GetLastError();
    }
    if(window && !switching && (s->changes&NTCON_EXE_STATE_MODAL) && kvm_session_set_frozen(s->kvm,!!s->holds))return ERROR_IO_DEVICE;
    BOOL display=s->changes&NTCON_EXE_STATE_DISPLAY;
    s->changes=0;
    if(!display)return 0;
    error=ntcon_exe_input_frame(s,window);
    if(error)return error;
    return kvm_session_publish_frame(s->kvm,(kvm_session_frame_publication){f->sequence,f->graphics!=NULL,!window})?ERROR_IO_DEVICE:0;
}

static DWORD ntcon_exe_handle(ntcon_exe_frontend_session *s,ntcon_exe_message *m)
{
    const kvm_types_input_event *event=&m->event;
    BOOL window=event->origin.source==KVM_TYPES_INPUT_WINDOW;
    if(window!=s->window || (lib_u64)s->source[window]!=event->origin.identity)return 0;
    lib_bool handled;
    switch(event->type){
    case KVM_TYPES_EVENT_WINDOW_VIEWPORT_CHANGED:
        kvm_session_take_viewport(s->kvm,event->origin.identity,&(kvm_types_window_viewport){0});
        return 0;
    case KVM_TYPES_EVENT_WINDOW_CLOSE:
        if(*kvm_session_get_selection(s->kvm)!=KVM_TYPES_SESSION_WINDOW)return 0;
        /* Use the registered action without mutating the physical close event. */
        event=&(const kvm_types_input_event){.type=KVM_TYPES_EVENT_HOTKEY,
            .data.hotkey.identifier=KVM_TYPES_TOGGLE_INTERFACE};
        /* fall through */
    case KVM_TYPES_EVENT_HOTKEY:{
        kvm_types_session_selection selection=*kvm_session_get_selection(s->kvm);
        if(kvm_session_handle_hotkey(s->kvm,event,&handled))return ERROR_IO_DEVICE;
        if(selection==*kvm_session_get_selection(s->kvm))return 0;
        s->changes|=NTCON_EXE_STATE_DISPLAY;
        return ntcon_exe_present(s);
    }
    default:return ntcon_exe_input_event(s,event,window,m->layout,m->controls);
    }
}

static DWORD ntcon_exe_detach(ntcon_exe_frontend_session *s)
{
    if(!s->frame)return 0;
    DWORD error=s->fault;
    ntcon_exe_input_finish(s);
    s->bound=FALSE;
    lib_status status=lib_console_broker_destroy(s->broker);
    s->broker=NULL;
    if(kvm_session_destroy_window(s->kvm))status=LIB_STATUS_IO_ERROR;
    if(kvm_session_destroy_console(s->kvm))status=LIB_STATUS_IO_ERROR;
    s->source[0]=s->source[1]=0;
    s->awaiting=0;
    InterlockedExchange(&s->window,0);
    if(!error)error=status?ERROR_IO_DEVICE:ntcon_exe_grid_restore(s,s->original);
    ntcon_exe_grid_dispose(s);
    compat_console_frontend_video_dispose(&s->video);
    s->frame=NULL;
    s->changes=0;
    return error;
}

static DWORD ntcon_exe_attach(ntcon_exe_frontend_session *s)
{
    if(s->bound)return ERROR_BUSY;
    if(!s->frame){
        DWORD error=ntcon_exe_grid_init(s,s->original);
        if(error)return error;
        s->inherited=FALSE;
        GetConsoleTitleA(s->caption,sizeof s->caption);
        s->caption[sizeof s->caption-1]=0;
        if((error=ntcon_exe_publish(s)) || (error=ntcon_exe_present(s)))return error;
    }
    DWORD error=s->frame && s->frame->graphics?0:ntcon_exe_input_begin(s);
    s->bound=!error;
    return error;
}

static DWORD ntcon_exe_command(ntcon_exe_frontend_session *s,enum ntcon_exe_operation action)
{
    if(action==NTCON_EXE_STATE_RETURN_CONSOLE)s->returned=TRUE;
    if(action==NTCON_EXE_STATE_RELEASE || action==NTCON_EXE_STATE_RETURN_CONSOLE)return ntcon_exe_detach(s);
    if(s->returned)return ERROR_INVALID_STATE;
    if(action==NTCON_EXE_STATE_ATTACH)return ntcon_exe_attach(s);
    DWORD error=ntcon_exe_present(s);
    if(error || !s->frame)return error;

    /* A cancelled caller can leave a reply in flight. Consume it before reusing the event. */
    const frontend_base_cancel *c=s->cancel;
    HANDLE waits[]={s->stop,s->ack,c?c->stop:NULL,c?c->worker:NULL};
    DWORD count=c?4:2;
    if(s->awaiting && WaitForMultipleObjects(count,waits,FALSE,INFINITE)!=1)return ERROR_OPERATION_ABORTED;
    ResetEvent(s->ack);
    InterlockedExchange(&s->awaiting,1+s->window);
    if(kvm_session_request_ack(s->kvm,s->window?KVM_TYPES_SESSION_WINDOW:KVM_TYPES_SESSION_CONSOLE)){
        s->awaiting=0;
        return ERROR_IO_DEVICE;
    }
    if(WaitForMultipleObjects(count,waits,FALSE,INFINITE)!=1)return ERROR_OPERATION_ABORTED;
    s->awaiting=0;
    return s->ack_status;
}

static DWORD WINAPI ntcon_exe_run_controller(void *context)
{
    ntcon_exe_frontend_session *s=context;
    HANDLE events[]={s->stop,s->wake};
    ntcon_exe_message *spare=NULL;
    DWORD room=0,error=0;
    while(!error){
        DWORD signal=WaitForMultipleObjects(ARRAYSIZE(events),events,FALSE,INFINITE);
        if(signal==WAIT_FAILED){error=GetLastError();break;}
        if(!signal)break;
        EnterCriticalSection(&s->lock);
        enum ntcon_exe_operation action=InterlockedExchange(&s->action,NTCON_EXE_STATE_IDLE);
        if(action){
            s->result=ntcon_exe_command(s,action);
            SetEvent(s->done);
        }
        AcquireSRWLockExclusive(&s->inbox);
        DWORD count=s->used,available=s->allocated;
        ntcon_exe_message *batch=s->queue;
        s->queue=spare;s->allocated=room;s->used=0;
        ReleaseSRWLockExclusive(&s->inbox);
        spare=batch;room=available;
        LONG controls=InterlockedExchange(&s->controls,0);
        if(s->frame){
            for(DWORD i=0;i<count && !error;i++)error=ntcon_exe_handle(s,batch+i);
            if(!error && action!=NTCON_EXE_STATE_DRAIN)error=ntcon_exe_present(s);
            if(!error && (controls&1))error=ntcon_exe_input_control(s,FALSE);
            if(!error && (controls&2))error=ntcon_exe_input_control(s,TRUE);
        }
        LeaveCriticalSection(&s->lock);
    }
    free(spare);
    EnterCriticalSection(&s->lock);
    DWORD last=ntcon_exe_detach(s);
    LeaveCriticalSection(&s->lock);
    if(kvm_session_destroy(s->kvm))last=ERROR_IO_DEVICE;
    return error?error:s->fault?s->fault:last;
}

static DWORD ntcon_exe_request(ntcon_exe_frontend_session *s,enum ntcon_exe_operation op,const frontend_base_cancel *cancel)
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
HANDLE ntcon_exe_frontend_session_ready(ntcon_exe_frontend_session *s){return s->input_ready;}
DWORD ntcon_exe_frontend_session_retire(ntcon_exe_frontend_session *s,BOOL park){return ntcon_exe_request(s,park?NTCON_EXE_STATE_RELEASE:NTCON_EXE_STATE_RETURN_CONSOLE,NULL);}

static SRWLOCK ntcon_exe_handler_lock;
static ntcon_exe_frontend_session *ntcon_exe_current_session;
static BOOL WINAPI ntcon_exe_on_signal(DWORD code)
{
    if(code>CTRL_BREAK_EVENT)return FALSE;
    AcquireSRWLockShared(&ntcon_exe_handler_lock);
    if(ntcon_exe_current_session)InterlockedOr(&ntcon_exe_current_session->controls,1L<<code);
    BOOL ok=ntcon_exe_current_session && SetEvent(ntcon_exe_current_session->wake);
    ReleaseSRWLockShared(&ntcon_exe_handler_lock);
    return ok;
}

DWORD ntcon_exe_frontend_session_destroy(ntcon_exe_frontend_session *s)
{
    DWORD result=0;
    AcquireSRWLockExclusive(&ntcon_exe_handler_lock);
    if(ntcon_exe_current_session==s){
        ntcon_exe_current_session=NULL;
        SetConsoleCtrlHandler(ntcon_exe_on_signal,FALSE);
    }
    ReleaseSRWLockExclusive(&ntcon_exe_handler_lock);
    if(s->thread){
        SetEvent(s->stop);
        if(WaitForSingleObject(s->thread,INFINITE)!=WAIT_OBJECT_0)return GetLastError();
        if(!GetExitCodeThread(s->thread,&result))result=GetLastError();
    }else kvm_session_destroy(s->kvm);
    kvm_base_publisher_dispose(&s->publisher);
    ntcon_exe_input_dispose(s);
    HANDLE owned[]={s->stop,s->input_ready,s->wake,s->done,s->ack,s->thread,s->input_handle,s->original};
    for(unsigned i=0;i<ARRAYSIZE(owned);i++)
        if(owned[i] && owned[i]!=INVALID_HANDLE_VALUE)CloseHandle(owned[i]);
    DeleteCriticalSection(&s->lock);
    free(s->queue);
    free(s);
    return result;
}

static DWORD ntcon_exe_start_controller(ntcon_exe_frontend_session *s)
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
        .delivery={ntcon_exe_receive,s,ntcon_exe_failed,s},
        .console={{{{'I',chord,KVM_TYPES_TOGGLE_INTERFACE,LIB_TRUE}},1}},
        .window.component={{{
            {'I',chord,KVM_TYPES_TOGGLE_INTERFACE,LIB_TRUE},{'F',chord,KVM_TYPES_TOGGLE_FULLSCREEN,LIB_TRUE},
            {'M',chord,KVM_TYPES_RELEASE_MOUSE,LIB_FALSE}},3}}
    };
    if(kvm_session_create(&config,&s->kvm) || kvm_session_bind_publisher(s->kvm,&s->publisher))
        return ERROR_NOT_ENOUGH_MEMORY;
    AcquireSRWLockExclusive(&ntcon_exe_handler_lock);
    if(ntcon_exe_current_session)error=ERROR_ALREADY_EXISTS;
    else if(!SetConsoleCtrlHandler(ntcon_exe_on_signal,TRUE))error=GetLastError();
    else ntcon_exe_current_session=s;
    ReleaseSRWLockExclusive(&ntcon_exe_handler_lock);
    if(error)return error;
    s->thread=CreateThread(NULL,0,ntcon_exe_run_controller,s,0,NULL);
    return s->thread?0:GetLastError();
}

DWORD ntcon_exe_frontend_session_create(ntcon_exe_frontend_session **out)
{
    ntcon_exe_frontend_session *s=calloc(1,sizeof(*s));
    if(!s)return ERROR_NOT_ENOUGH_MEMORY;
    if(kvm_base_publisher_initialize(&s->publisher)){free(s);return ERROR_NOT_ENOUGH_MEMORY;}
    InitializeCriticalSection(&s->lock);
    DWORD error=ntcon_exe_start_controller(s);
    if(error)ntcon_exe_frontend_session_destroy(s);
    else *out=s;
    return error;
}

#include "console_channel.inc"
