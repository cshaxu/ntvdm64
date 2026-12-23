#include "console_channel.h"
#include "grid.h"
#include "input.h"
#include "kvm/session/session_interface.h"
#include "lib/console-broker/console_interface.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

struct source { frontend_session *session; BOOL window; volatile LONG64 id; };
typedef struct {
    kvm_input_event event;
    BOOL window;
    HKL layout;
    DWORD controls;
} message;
struct frontend_session {
    CRITICAL_SECTION lock,serial;
    HANDLE request,control[2];
    enum { Attach,Release,ReturnConsole,Drain } action;
    BOOL frozen,caption_changed,inherited,initialized;
    DWORD result;
    SRWLOCK queue_lock;
    HANDLE thread,wake,stop,done,input_ready,ack,input_handle,original;
    struct source source[2];
    message *queue;
    size_t used,allocated;
    volatile LONG fault,ack_status;
    kvm_session *kvm;
    kvm_publisher publisher;
    console_broker *broker;
    frontend_grid grid;
    frontend_input input;
    frontend_video video;
    BOOL snapshot,batch,window,graphics,returned,dirty,parked;
    volatile LONG awaiting,window_input;
    const frontend_base_cancel *cancel;
    BOOL bound;
    DWORD holds,sequence,width,height;
    char caption[CONSOLE_IO_TITLE_BYTES];
};
static DWORD publish(frontend_session *);
#include "grid.inc"
#include "input.inc"

static void failed(void *context,lib_u64 id,lib_status status)
{
    frontend_session *s=((struct source *)context)->session;
    (void)id;(void)status;
    InterlockedExchange(&s->fault,ERROR_IO_DEVICE);
    SetEvent(s->stop);
}
static lib_bool receive(void *context,const kvm_input_event *e)
{
    struct source *from=context;
    frontend_session *s=from->session;
    if(!e->source_identity)return LIB_TRUE;
    LONG64 current=InterlockedCompareExchange64(&from->id,e->source_identity,0);
    if(current && (lib_u64)current!=e->source_identity)return LIB_TRUE;
    if(e->type==KVM_EVENT_ACK){
        LONG leaf=from->window?2:1;
        if(s->awaiting!=leaf)return LIB_TRUE;
        InterlockedExchange(&s->ack_status,e->data.ack.status ? ERROR_IO_DEVICE : 0);
        return SetEvent(s->ack)!=0;
    }
    /* Keep raw records already accepted during a CAI cutover. Later Console
       records must not leak into an active Window. */
    if(!from->window && s->window_input)return LIB_TRUE;
    AcquireSRWLockExclusive(&s->queue_lock);
    if(s->used==s->allocated){
        size_t count=s->allocated?s->allocated*2:32;
        message *p=realloc(s->queue,count*sizeof(*p));
        if(!p){
            ReleaseSRWLockExclusive(&s->queue_lock);
            failed(context,e->source_identity,LIB_STATUS_NO_MEMORY);
            return LIB_FALSE;
        }
        s->queue=p;s->allocated=count;
    }
    s->queue[s->used++]=(message){*e,from->window,GetKeyboardLayout(0),
        from->window?input_native_controls():0};
    ReleaseSRWLockExclusive(&s->queue_lock);
    return SetEvent(s->wake)!=0;
}
static DWORD publish(frontend_session *s)
{
    kvm_frame_output output=kvm_publisher_output(&s->publisher);
    const kvm_window_frame *frame;
    if(output.capture(output.context,1,grid_capture,s,&frame))return ERROR_INVALID_DATA;
    if(!frame)return 0;
    s->sequence=frame->sequence;
    s->graphics=frame->graphics!=NULL;
    s->width=s->graphics ? frame->graphics->width : frame->text->text_columns*8;
    s->height=s->graphics ? frame->graphics->height : frame->text->text_rows*
        (frame->text->font_height?frame->text->font_height:16);
    if(s->bound && !s->input.attached){
        DWORD error=input_begin(s);
        if(error)return error;
    }
    s->dirty=TRUE;
    return SetEvent(s->wake)?0:GetLastError();
}

static DWORD metadata_op(frontend_session *s,const console_io_request *q,console_io_reply *r)
{
    DWORD mode=q->state.mode,count=q->state.count;
    char *str=(char *)r->data;
    SetLastError(0);
    switch(q->operation){
    case CONSOLE_IO_WINDOW_MODAL:
        if(!count || (mode?count>MAXDWORD-s->holds:count>s->holds))return ERROR_INVALID_PARAMETER;
        s->holds=mode?s->holds+count:s->holds-count;
        break;
    case CONSOLE_IO_SET_TITLE_A:
        if(!SetConsoleTitleA((char *)q->data))return GetLastError();
        strncpy_s(s->caption,sizeof s->caption,(char *)q->data,_TRUNCATE);
        s->inherited=FALSE;
        s->caption_changed=TRUE;
        break;
    case CONSOLE_IO_PUBLISH_TITLE_A:
        s->inherited=TRUE;
        s->caption_changed=TRUE;
        memcpy(s->caption,q->data,q->bytes);
        break;
    case CONSOLE_IO_GET_HANDOFF_TITLE_A:
        if(s->inherited)strcpy_s(str,CONSOLE_IO_TITLE_BYTES,s->caption);
        else if(!GetConsoleTitleA(str,CONSOLE_IO_TITLE_BYTES) && GetLastError())return GetLastError();
        str[CONSOLE_IO_TITLE_BYTES-1]=0;
        r->bytes=(DWORD)strlen(str)+1;
        return 0;
    case CONSOLE_IO_GET_TITLE_A:
        memset(str,0x55,count);
        r->state.count=GetConsoleTitleA(str,count);
        if(count && (r->state.count || !*str))r->bytes=min(count,r->state.count+1);
        return r->state.count?0:GetLastError();
    case CONSOLE_IO_KEYBOARD_LAYOUT:{
        typedef BOOL (WINAPI *query_layout)(LPSTR);
        query_layout layout=(query_layout)GetProcAddress(GetModuleHandleW(L"kernel32"),"GetConsoleKeyboardLayoutNameA");
        if(!layout)return ERROR_CALL_NOT_IMPLEMENTED;
        if(!layout(str))return GetLastError();
        r->bytes=KL_NAMELENGTH;
        return 0;
    }
    case CONSOLE_IO_WINDOW_QUERY:{
        HWND hwnd=GetConsoleWindow();
        POINT p={q->state.x,q->state.y};
        RECT rc;
        switch(mode){
        case CONSOLE_WINDOW_TEXT_FRAME_REQUIRED:r->state.left=s->window;return 0;
        case CONSOLE_WINDOW_PRESENTATION_ONLY:return 0;
        case CONSOLE_WINDOW_ICONIC:r->state.left=IsIconic(hwnd);return 0;
        case CONSOLE_WINDOW_CLIENT_TO_SCREEN:
            if(!hwnd || !ClientToScreen(hwnd,&p))return ERROR_INVALID_WINDOW_HANDLE;
            r->state.left=p.x;r->state.top=p.y;return 0;
        case CONSOLE_WINDOW_CLIENT_RECT:
            if(!hwnd || !GetClientRect(hwnd,&rc))return ERROR_INVALID_WINDOW_HANDLE;
            r->state.left=rc.left;r->state.top=rc.top;r->state.right=rc.right;r->state.bottom=rc.bottom;
            return 0;
        default:return ERROR_CALL_NOT_IMPLEMENTED;
        }
    }
    default:return ERROR_INVALID_FUNCTION;
    }
    return SetEvent(s->wake)?0:GetLastError();
}
/* The session control thread owns both KVM leaves and the native lease.
 * No callback can wait for the reader or for a presentation operation. */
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
            if(s->awaiting==2)s->awaiting=0;
            s->source[1].id=0;
        }
        s->window=window;
        InterlockedExchange(&s->window_input,window);
        s->dirty=TRUE;
    }
    if(s->caption_changed && window){
        WCHAR wide[CONSOLE_IO_TITLE_BYTES];
        char title[3*CONSOLE_IO_TITLE_BYTES];
        if(!MultiByteToWideChar(CP_ACP,0,s->caption,-1,wide,ARRAYSIZE(wide)) ||
           !WideCharToMultiByte(CP_UTF8,0,wide,-1,title,sizeof title,NULL,NULL))return GetLastError();
        if(strlen(title)>=128){
            int n=127;
            while((title[n]&0xc0)==0x80)--n;
            title[n]=0;
        }
        if(kvm_session_set_title(s->kvm,title))return ERROR_IO_DEVICE;
        s->caption_changed=FALSE;
    }
    if(s->frozen!=(s->holds!=0)){
        s->frozen=s->holds!=0;
        if(kvm_session_set_frozen(s->kvm,!!s->frozen))return ERROR_IO_DEVICE;
    }
    if(!s->dirty || !s->sequence)return 0;
    s->dirty=FALSE;
    DWORD error=input_geometry(s,(WORD)s->width,(WORD)s->height,window);
    if(error)return error;
    return kvm_session_publish_frame(s->kvm,s->sequence,!!window,!window)?ERROR_IO_DEVICE:0;
}

static DWORD handle(frontend_session *s,message *m)
{
    kvm_input_event *e=&m->event;
    if(e->source_identity!=(lib_u64)s->source[m->window].id)return 0;
    if(m->window!=s->window && (m->window || e->type!=KVM_EVENT_KEY))return 0;
    if(e->type==KVM_EVENT_WINDOW_VIEWPORT_CHANGED){
        kvm_window_viewport viewport;
        kvm_session_take_viewport(s->kvm,e->source_identity,&viewport);
        return 0;
    }
    if(e->type==KVM_EVENT_WINDOW_CLOSE){
        if(*kvm_session_get_selection(s->kvm)!=KVM_SESSION_WINDOW)return 0;
        e->type=KVM_EVENT_HOTKEY;
        strcpy_s((char *)e->data.hotkey.identifier,KVM_HOTKEY_IDENTIFIER_CAPACITY,KVM_TOGGLE_INTERFACE);
    }
    if(e->type==KVM_EVENT_HOTKEY){
        lib_bool handled;
        if(kvm_session_handle_hotkey(s->kvm,e,&handled))return ERROR_IO_DEVICE;
        s->caption_changed=TRUE;
        return repaint(s);
    }
    if(e->type==KVM_EVENT_SOURCE_RETIRED)return 0;
    if(e->type==KVM_EVENT_INPUT_RESET)return input_reset(s);
    return input_event(s,e,m->window,m->layout,m->controls);
}

static DWORD release_console(frontend_session *s)
{
    if(!s->broker)return 0;
    input_finish(s);
    s->bound=FALSE;
    DWORD error=console_broker_destroy(s->broker)?ERROR_IO_DEVICE:0;
    s->broker=NULL;
    if(kvm_session_destroy_window(s->kvm))error=ERROR_IO_DEVICE;
    if(kvm_session_destroy_console(s->kvm))error=ERROR_IO_DEVICE;
    s->source[0].id=s->source[1].id=0;
    s->awaiting=0;
    s->window=FALSE;
    InterlockedExchange(&s->window_input,0);
    if(!error)error=grid_restore(s,s->original);
    return error;
}

static DWORD command(frontend_session *s)
{
    if(s->action==ReturnConsole)s->returned=TRUE;
    if(s->action==Release || s->action==ReturnConsole)return release_console(s);
    if(s->returned)return ERROR_INVALID_STATE;
    if(s->action==Attach){
        if(!s->broker){
            if(s->parked){
                grid_dispose(s);
                s->grid=(frontend_grid){0};
                s->sequence=0;
                s->graphics=FALSE;
                DWORD error=grid_init(s,s->original);
                if(error)return error;
            }
            if(kvm_session_create_console(s->kvm) ||
                console_broker_create(kvm_session_console(s->kvm),CONSOLE_BROKER_RAW_EVENTS,&s->broker))
                return ERROR_IO_DEVICE;
            s->parked=TRUE;
            s->inherited=FALSE;
            s->caption_changed=TRUE;
            GetConsoleTitleA(s->caption,sizeof s->caption);
            s->caption[sizeof s->caption-1]=0;
            DWORD error=publish(s);
            if(error)return error;
        }
        if(s->bound)return ERROR_BUSY;
        DWORD error=s->graphics?0:input_begin(s);
        s->bound=!error;
        return error;
    }
    DWORD error=repaint(s);
    if(error || !s->sequence)return error;
    /* No second control can start until the one outstanding reply is consumed.
       Cancellation closes this wait permanently before the next reader. */
    HANDLE events[]={s->stop,s->ack,s->cancel?s->cancel->stop:NULL,s->cancel?s->cancel->worker:NULL};
    DWORD count=s->cancel?4:2;
    if(s->awaiting && WaitForMultipleObjects(count,events,FALSE,INFINITE)!=1)return ERROR_OPERATION_ABORTED;
    ResetEvent(s->ack);
    InterlockedExchange(&s->awaiting,s->window?2:1);
    if(kvm_session_request_ack(s->kvm,s->window?KVM_SESSION_WINDOW:KVM_SESSION_CONSOLE)){
        InterlockedExchange(&s->awaiting,0);
        return ERROR_IO_DEVICE;
    }
    if(WaitForMultipleObjects(count,events,FALSE,INFINITE)!=1)return ERROR_OPERATION_ABORTED;
    s->awaiting=0;
    return s->ack_status;
}

static DWORD WINAPI controller(void *opaque)
{
    frontend_session *s=opaque;
    message *pending=NULL;
    size_t capacity=0;
    HANDLE waits[]={s->stop,s->request,s->wake,s->control[0],s->control[1]};
    DWORD error=0;
    while(!error){
        DWORD wake=WaitForMultipleObjects(ARRAYSIZE(waits),waits,FALSE,INFINITE);
        if(wake==WAIT_FAILED){error=GetLastError();break;}
        if(!wake)break;
        EnterCriticalSection(&s->lock);
        if(wake==1){
            s->result=command(s);
            SetEvent(s->done);
        }else if(wake>=3){
            if(s->broker)error=input_control(s,wake==4);
        }else{
            AcquireSRWLockExclusive(&s->queue_lock);
            size_t count=s->used,next=s->allocated;
            message *batch=s->queue;
            s->queue=pending;s->used=0;s->allocated=capacity;
            ReleaseSRWLockExclusive(&s->queue_lock);
            pending=batch;capacity=next;
            if(s->broker){
                for(size_t i=0;i<count && !error;++i)error=handle(s,&pending[i]);
                if(!error)error=repaint(s);
            }
        }
        LeaveCriticalSection(&s->lock);
    }
    free(pending);
    EnterCriticalSection(&s->lock);
    DWORD cleanup=release_console(s);
    LeaveCriticalSection(&s->lock);
    if(kvm_session_destroy(s->kvm))cleanup=ERROR_IO_DEVICE;
    s->kvm=NULL;
    return error?error:s->fault?s->fault:cleanup;
}
static DWORD request(frontend_session *s,int action,const frontend_base_cancel *cancel)
{
    HANDLE events[]={s->done,s->thread};
    EnterCriticalSection(&s->serial);
    s->action=action;
    s->cancel=cancel;
    SetEvent(s->request);
    /* The controller observes cancellation. Keep its borrowed handles alive
       until the operation finishes or the controller exits. */
    DWORD signal=WaitForMultipleObjects(2,events,FALSE,INFINITE);
    s->cancel=NULL;
    DWORD result=signal?ERROR_OPERATION_ABORTED:s->result;
    LeaveCriticalSection(&s->serial);
    return result;
}
static DWORD drain(frontend_session *s,DWORD serial,const frontend_base_cancel *cancel)
{
    (void)serial;
    return request(s,Drain,cancel);
}
HANDLE frontend_session_ready(frontend_session *s){return s->input_ready;}
DWORD frontend_session_park(frontend_session *s){return request(s,Release,NULL);}
DWORD frontend_session_return_console(frontend_session *s){return request(s,ReturnConsole,NULL);}
void frontend_session_cancel(frontend_session *s){SetEvent(s->stop);}

static SRWLOCK root_lock;
static frontend_session *root;
static BOOL WINAPI interrupt(DWORD event)
{
    if(event>CTRL_BREAK_EVENT)return FALSE;
    AcquireSRWLockShared(&root_lock);
    BOOL accepted=root && SetEvent(root->control[event]);
    ReleaseSRWLockShared(&root_lock);
    return accepted;
}

DWORD frontend_session_destroy(frontend_session *s)
{
    DWORD status=0;
    AcquireSRWLockExclusive(&root_lock);
    if(root==s){
        root=NULL;
        SetConsoleCtrlHandler(interrupt,FALSE);
    }
    ReleaseSRWLockExclusive(&root_lock);
    if(s->thread){
        frontend_session_cancel(s);
        if(WaitForSingleObject(s->thread,INFINITE)!=WAIT_OBJECT_0)return GetLastError();
        if(!GetExitCodeThread(s->thread,&status))status=GetLastError();
    }else if(s->kvm)kvm_session_destroy(s->kvm);
    if(s->initialized)kvm_publisher_dispose(&s->publisher);
    grid_dispose(s);
    frontend_video_dispose(&s->video);
    input_dispose(s);
    HANDLE owned[]={s->stop,s->input_ready,s->request,s->done,s->wake,s->ack,
                    s->control[0],s->control[1],s->thread,s->original,s->input_handle};
    for(unsigned i=0;i<ARRAYSIZE(owned);++i)
        if(owned[i] && owned[i]!=INVALID_HANDLE_VALUE)CloseHandle(owned[i]);
    DeleteCriticalSection(&s->lock);
    DeleteCriticalSection(&s->serial);
    free(s->queue);
    free(s);
    return status;
}
static DWORD initialize(frontend_session *s)
{
    InitializeCriticalSection(&s->lock);
    InitializeCriticalSection(&s->serial);
    HANDLE *handles[]={&s->stop,&s->input_ready,&s->request,&s->done,&s->wake,&s->ack,&s->control[0],&s->control[1]};
    for(unsigned i=0;i<ARRAYSIZE(handles);++i)
        if(!(*handles[i]=CreateEventW(NULL,i<2,FALSE,NULL)))return GetLastError();
    DWORD access=GENERIC_READ|GENERIC_WRITE,share=FILE_SHARE_READ|FILE_SHARE_WRITE;
    s->original=CreateFileW(L"CONOUT$",access,share,NULL,OPEN_EXISTING,0,NULL);
    s->input_handle=CreateFileW(L"CONIN$",access,share,NULL,OPEN_EXISTING,0,NULL);
    DWORD error=grid_init(s,s->original);
    if(error)return error;
    const lib_u8 mods=LIB_KEY_MODIFIER_CONTROL|LIB_KEY_MODIFIER_ALT;
    s->source[0].session=s;
    s->source[1]=(struct source){s,TRUE};
    kvm_session_options options={
        .console_input={receive,s->source,failed,s->source,{{{'I',mods,KVM_TOGGLE_INTERFACE,LIB_TRUE}},1}},
        .window_input={receive,s->source+1,failed,s->source+1,{{
            {'I',mods,KVM_TOGGLE_INTERFACE,LIB_TRUE},{'F',mods,KVM_TOGGLE_FULLSCREEN,LIB_TRUE},
            {'M',mods,KVM_RELEASE_MOUSE,LIB_FALSE}},3}}
    };
    if(kvm_publisher_initialize(&s->publisher))return ERROR_NOT_ENOUGH_MEMORY;
    s->initialized=TRUE;
    if(kvm_session_create(&options,&s->kvm) ||
        kvm_session_bind_publisher(s->kvm,&s->publisher))return ERROR_NOT_ENOUGH_MEMORY;
    AcquireSRWLockExclusive(&root_lock);
    if(root)error=ERROR_ALREADY_EXISTS;
    else if(!SetConsoleCtrlHandler(interrupt,TRUE))error=GetLastError();
    else root=s;
    ReleaseSRWLockExclusive(&root_lock);
    if(error)return error;
    s->thread=CreateThread(NULL,0,controller,s,0,NULL);
    return s->thread?0:GetLastError();
}
DWORD frontend_session_create(frontend_session **out)
{
    frontend_session *s=calloc(1,sizeof(*s));
    if(!s)return ERROR_NOT_ENOUGH_MEMORY;
    DWORD error=initialize(s);
    if(error)frontend_session_destroy(s);
    else *out=s;
    return error;
}

#include "channel.inc"
