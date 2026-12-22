#include "frontend_session.h"
#include "console_frontend.h"
#include "window_controller.h"
#include "window_keyboard.h"
#include "window_mouse.h"
#include "window_frame.h"
#include "common/protocol/frontend_lifecycle.h"
#include "lib-nxvm/lib/kvm-window/render.h"
#include "compat/include/console_grid.h"
#include <stdlib.h>

typedef enum { Attach, Detach, Park, Restore } command;
typedef struct { INPUT_RECORD record; uint64_t source,tag; } sample;
typedef struct key_log key_log;
struct frontend_session {
    CRITICAL_SECTION io_lock,transaction;
    HANDLE thread,stop,input_ready,video_committed,changed,request,done,control[2];
    command action;
    const void *target,*owner;
    DWORD result,window_error;
    HANDLE console_input,console_output,logical_surface,console_surface;
    SMALL_RECT logical_window;
    COORD attempted_canvas;
    DWORD original_input_mode,parked_input_mode;
    CONSOLE_CURSOR_INFO original_cursor;
    uint32_t original_palette[16];
    BOOL original_cursor_saved,original_palette_saved,input_mode_saved,parked,console_return_frozen;
    char caption[CONSOLE_IO_TITLE_BYTES];
    BOOL pushed,inherited,window_active;
    volatile LONG display_request;
    uint32_t title_epoch,text_revision,video_serial,committed_video_serial;
    console_text_configuration text_configuration;
    const frontend_video *video,*committed_video;
    frontend_window_controller *window;
    frontend_keyboard_delivery keyboard;
    frontend_window_mouse window_mouse;
    frontend_console_keys console_keys;
    sample *queue;
    DWORD head,count,capacity;
    uint64_t source,receipt;
    key_log *logs;
};
#include "surface.inc"
#include "input.inc"

DWORD frontend_session_enter(frontend_session *s,const void *owner)
{
    if(!s || !owner)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&s->io_lock);
    if(s->owner==owner && !s->console_return_frozen)return 0;
    LeaveCriticalSection(&s->io_lock);
    return ERROR_NOT_READY;
}
void frontend_session_leave(frontend_session *s){LeaveCriticalSection(&s->io_lock);}
void frontend_session_snapshot_begin(frontend_session *s){EnterCriticalSection(&s->io_lock);}
void frontend_session_snapshot_end(frontend_session *s){frontend_session_leave(s);}
HANDLE frontend_session_ready(frontend_session *s){return s->input_ready;}
BOOL frontend_session_text_frame_required(frontend_session *s)
{ return frontend_window_mode(s->window)==FRONTEND_DISPLAY_WINDOW; }
BOOL frontend_session_window_clip_owned(frontend_session *s){return s->window_active;}
DWORD frontend_session_window_modal(frontend_session *s,BOOL acquire,DWORD depth)
{ return frontend_window_modal(s->window,acquire,depth); }
DWORD frontend_session_display(frontend_session *s,BOOL window)
{
    if(!s)return ERROR_INVALID_PARAMETER;
    if(!WaitForSingleObject(s->stop,0))return ERROR_OPERATION_ABORTED;
    InterlockedExchange(&s->display_request,window ? 2 : 1);
    return SetEvent(s->changed) ? 0 : GetLastError();
}
void frontend_session_console_title_changed(frontend_session *s){SetEvent(s->changed);}
void frontend_session_worker_title(frontend_session *s,const void *owner,const char *text)
{
    if(s->owner!=owner)return;
    strcpy_s(s->caption,sizeof(s->caption),text);
    s->pushed=TRUE;
    SetEvent(s->changed);
}
uint32_t frontend_session_title_epoch(frontend_session *s){return s->title_epoch;}
static DWORD console_title(char *text,DWORD size)
{
    SetLastError(0);
    DWORD n=GetConsoleTitleA(text,size);
    text[min(n,size-1)]=0;
    return n ? 0 : GetLastError();
}
DWORD frontend_session_handoff_title(frontend_session *s,char *text,DWORD size)
{
    if(!s || !text || size<sizeof(s->caption))return ERROR_INVALID_PARAMETER;
    if(!s->inherited)return console_title(text,size);
    strcpy_s(text,size,s->caption);
    return 0;
}

static DWORD collect_console(frontend_session *s)
{
    typedef BOOL (WINAPI *reader)(HANDLE,INPUT_RECORD *,DWORD,DWORD *,USHORT);
    reader read_now=(reader)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"ReadConsoleInputExW");
    frontend_console_batch b={&s->console_keys};
    DWORD pending,n,error;
    if(!read_now)return ERROR_CALL_NOT_IMPLEMENTED;
    if(!GetNumberOfConsoleInputEvents(s->console_input,&pending))return GetLastError();
    while(pending){
        INPUT_RECORD raw[64],out[68];
        if(!read_now(s->console_input,raw,min(pending,64),&n,2))return GetLastError();
        if(!n)break;
        pending-=n;
        if(s->window_active)continue;
        b.next=out;
        for(DWORD i=0;i<n;i++){
            INPUT_RECORD *r=raw+i;
            switch(r->EventType){
            case KEY_EVENT:
                if((error=frontend_console_key(&b,r)))return error;
                continue;
            case WINDOW_BUFFER_SIZE_EVENT:
                if((error=frontend_session_project_text(s)))return error;
                continue;
            case FOCUS_EVENT:
                if(!r->Event.FocusEvent.bSetFocus)kvm_hotkey_matcher_discard(&s->console_keys.matcher);
                break;
            case MOUSE_EVENT:{
                CONSOLE_SCREEN_BUFFER_INFO info;
                if(!GetConsoleScreenBufferInfo(s->console_output,&info))return GetLastError();
                COORD p=r->Event.MouseEvent.dwMousePosition;
                p.X-=info.srWindow.Left;
                p.Y-=info.srWindow.Top;
                if(!in_page(p,extent(info.srWindow)) || !in_page(p,extent(s->logical_window)))continue;
                r->Event.MouseEvent.dwMousePosition=(COORD){p.X+s->logical_window.Left,p.Y+s->logical_window.Top};
                break;
            }}
            *b.next++=*r;
        }
        if((error=accept_input(s,out,(DWORD)(b.next-out))))return error;
    }
    return b.window ? frontend_session_display(s,TRUE) : 0;
}
static DWORD route(void *context,BOOL window,BOOL graphics)
{
    frontend_session *s=context;
    DWORD status;
    (void)graphics;
    if(!window && (status=frontend_window_mouse_leave(&s->window_mouse,accept_input,s)))return status;
    if(window!=s->window_active){
        if(s->owner && (status=collect_console(s)))return status;
        if(s->source==UINT64_MAX)return ERROR_ARITHMETIC_OVERFLOW;
        if(window && !s->console_surface){
            CONSOLE_CURSOR_INFO hidden={1,FALSE};
            HANDLE page=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
                NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
            if(page==INVALID_HANDLE_VALUE)return GetLastError();
            s->console_surface=page;
            if(!SetConsoleCursorInfo(page,&hidden))return GetLastError();
        }
        if(!SetConsoleActiveScreenBuffer(window ? s->console_surface : s->console_output))return GetLastError();
        if(window && (status=retire(s)))return SetConsoleActiveScreenBuffer(s->console_output) ? status : GetLastError();
        if(!window)++s->source;
        kvm_hotkey_matcher_discard(&s->console_keys.matcher);
        s->window_active=window;
    }
    return window && s->window_mouse.width ? frontend_window_mouse_enter(&s->window_mouse,accept_input,s) : 0;
}

static void reset_frame(frontend_session *s)
{
    s->video=s->committed_video=NULL;
    s->video_serial=s->committed_video_serial=0;
    s->window_mouse=(frontend_window_mouse){0};
    SetEvent(s->video_committed);
}
static DWORD change_owner(frontend_session *s)
{
    DWORD error=0;
    if(s->action==Restore){
        error=restore_borrowed_console(s,TRUE);
        if(!error)s->console_return_frozen=TRUE;
    }else if(s->action==Park){
        if(s->owner)return ERROR_BUSY;
        if(s->parked)return 0;
        if(!GetConsoleMode(s->console_input,&s->parked_input_mode))return GetLastError();
        error=restore_borrowed_console(s,TRUE);
        if(!error)s->parked=TRUE;
    }else{
        BOOL attach=s->action==Attach;
        if(s->owner && s->owner!=s->target)return ERROR_BUSY;
        if(!!s->owner==attach)return 0;
        if(attach && s->parked){
            CONSOLE_SCREEN_BUFFER_INFO info;
            HANDLE page;
            if(!GetConsoleScreenBufferInfo(s->console_output,&info))return GetLastError();
            if((error=clone_grid(s->console_output,&page)))return error;
            replace_page(s,page,info.srWindow);
            if(!SetConsoleMode(s->console_input,s->parked_input_mode))return GetLastError();
            s->parked=s->inherited=FALSE;
            ++s->title_epoch;
        }
        if(!attach && frontend_window_graphics_visible(s->window))error=frontend_window_suspend_input(s->window,TRUE);
        else if(s->window_mouse.width)error=frontend_session_text_frame_required(s) ?
            frontend_window_poll(s->window) : frontend_window_clear(s->window);
        if(error)return error;
        /* Typeahead survives handoff. Mouse coordinates belong to the old frame. */
        DWORD kept=0;
        for(DWORD i=0;i<s->count;i++){
            sample item=s->queue[s->head+i];
            if(item.record.EventType!=MOUSE_EVENT && item.record.EventType!=CONSOLE_INPUT_FRAME_MOUSE)
                s->queue[kept++]=item;
        }
        s->head=0;
        s->count=kept;
        if(!attach){
            if(s->pushed)s->inherited=TRUE;
            for(key_log *l=s->logs;l;l=l->next)if(l->owner==s->owner){
                l->defer=FALSE;
                l->base=l->keys;
                l->used=0;
            }
        }
        s->owner=attach ? s->target : NULL;
        s->pushed=FALSE;
        reset_frame(s);
        return signal_input(s);
    }
    if(!error)kvm_hotkey_matcher_discard(&s->console_keys.matcher);
    return error;
}
static DWORD paint(frontend_session *s)
{
    if(s->console_return_frozen)return 0;
    DWORD error;
    char title[CONSOLE_IO_TITLE_BYTES];
    if(s->pushed || !console_title(title,sizeof(title)))
        frontend_window_set_title(s->window,s->pushed ? s->caption : title);
    if((s->owner || s->window_active) && (error=collect_console(s)))return error;
    if(s->window_mouse.width && (error=frontend_window_poll(s->window)))return error;
    LONG mode=InterlockedExchange(&s->display_request,0);
    if(mode && (error=frontend_window_select(s->window,mode==2 ? FRONTEND_DISPLAY_WINDOW : FRONTEND_DISPLAY_CONSOLE)))
        return error;
    const frontend_video *v=s->video;
    if(!v || v->published_serial==s->video_serial || (v->pending && !v->pixels))return 0;
    if(v->pixels){
        lib_u32 w,h;
        kvm_window_frame_storage *writer=frontend_window_writer(s->window);
        if((error=frontend_window_decode_frame(v,writer)))return error;
        if(!kvm_window_frame_size(&writer->frame,&w,&h))return ERROR_INVALID_DATA;
        if((error=frontend_window_mouse_geometry(&s->window_mouse,w,h)))return error;
        if((error=frontend_window_present(s->window,v->description.kind==CONSOLE_VIDEO_DIB)))return error;
        if(s->window_active && (error=frontend_window_mouse_enter(&s->window_mouse,accept_input,s)))return error;
        if((error=frontend_window_suspend_input(s->window,FALSE)))return error;
    }else if((error=frontend_window_clear(s->window)))return error;
    s->committed_video=v;
    s->committed_video_serial=s->video_serial=v->published_serial;
    return SetEvent(s->video_committed) ? 0 : GetLastError();
}
static SRWLOCK handler_lock=SRWLOCK_INIT;
static frontend_session *root_session;
static BOOL WINAPI on_control(DWORD index)
{
    if(index>CTRL_BREAK_EVENT)return FALSE;
    AcquireSRWLockShared(&handler_lock);
    BOOL sent=root_session && SetEvent(root_session->control[index]);
    ReleaseSRWLockShared(&handler_lock);
    return sent;
}
static DWORD control_keys(frontend_session *s,DWORD brk)
{
    INPUT_RECORD keys[4]={0};
    if(!s->owner || s->console_return_frozen)return 0;
    for(int i=0;i<4;i++){
        BOOL ctrl=i==0 || i==3;
        keys[i].EventType=KEY_EVENT;
        keys[i].Event.KeyEvent=(KEY_EVENT_RECORD){i<2,1,ctrl ? VK_CONTROL : brk ? VK_CANCEL : 'C',
            ctrl ? 0x1d : brk ? 0x46 : 0x2e,{i==1 ? 3 : 0},i==3 ? 0 : LEFT_CTRL_PRESSED};
    }
    DWORD error=reserve(s,4,FALSE);
    if(!error)for(int i=0;i<4;i++)s->queue[s->head+s->count-4+i]=(sample){keys[i]};
    return error;
}
static DWORD WINAPI present(void *context)
{
    frontend_session *s=context;
    frontend_window_callbacks callbacks={s,receive_event,route};
    DWORD error=frontend_window_create(&s->window,&callbacks,"");
    if(error)return error;
    HANDLE events[]={s->stop,s->request,s->changed,frontend_window_wake(s->window),
        s->control[0],s->control[1],s->console_input};
    DWORD n=6;
    for(;;){
        DWORD wake=WaitForMultipleObjects(n,events,FALSE,INFINITE);
        if(!wake || wake==WAIT_FAILED){error=wake ? GetLastError() : ERROR_OPERATION_ABORTED;break;}
        EnterCriticalSection(&s->io_lock);
        for(DWORD i=0;i<2 && !error;i++)
            if(wake==4+i || !WaitForSingleObject(s->control[i],0))error=control_keys(s,i);
        if(wake==1){
            s->result=change_owner(s);
            if(!SetEvent(s->done))error=GetLastError();
        }
        if(!error)error=paint(s);
        n=!s->console_return_frozen && (s->owner || s->window_active) ? 7 : 6;
        LeaveCriticalSection(&s->io_lock);
        if(error==ERROR_RETRY)error=0;
        if(error)break;
    }
    DWORD ending=frontend_window_destroy(s->window);
    s->window=NULL;
    s->window_error=ending;
    return error ? error : ending;
}

/* One synchronous request slot. No caller waits holding the presentation lock. */
static DWORD wait_result(frontend_session *s,HANDLE event,const frontend_base_cancel *cancel)
{
    HANDLE handles[]={event,s->stop,s->thread,cancel ? cancel->stop : NULL,cancel ? cancel->worker : NULL};
    DWORD w=WaitForMultipleObjects(cancel ? 5 : 3,handles,FALSE,INFINITE),status;
    if(w==WAIT_FAILED)return GetLastError();
    if(w!=2)return w ? ERROR_OPERATION_ABORTED : 0;
    if(!GetExitCodeThread(s->thread,&status))return GetLastError();
    return status ? status : ERROR_BROKEN_PIPE;
}
static DWORD submit(frontend_session *s,command op,const void *owner)
{
    if(!s)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&s->transaction);
    s->target=owner;
    s->action=op;
    DWORD error=SetEvent(s->request) ? wait_result(s,s->done,NULL) : GetLastError();
    if(!error)error=s->result;
    LeaveCriticalSection(&s->transaction);
    return error;
}
DWORD frontend_session_bind(frontend_session *s,const void *owner,BOOL active)
{ return owner ? submit(s,active ? Attach : Detach,owner) : ERROR_INVALID_PARAMETER; }
DWORD frontend_session_park(frontend_session *s){return submit(s,Park,NULL);}
DWORD frontend_session_return_console(frontend_session *s){return submit(s,Restore,NULL);}
DWORD frontend_session_present_barrier(frontend_session *s,const void *owner,const frontend_video *v,
    uint32_t serial,const frontend_base_cancel *cancel)
{
    if(!v || !serial || !cancel || !cancel->stop || !cancel->worker)return ERROR_INVALID_PARAMETER;
    for(;;){
        DWORD error=frontend_session_enter(s,owner);
        if(error)return error;
        BOOL reached=s->committed_video==v && s->committed_video_serial>=serial;
        if(s->video!=v || v->published_serial<serial || (reached && s->committed_video_serial!=serial))
            error=ERROR_NOT_READY;
        else if(!reached && !ResetEvent(s->video_committed))error=GetLastError();
        frontend_session_leave(s);
        if(error || reached)return error;
        if((error=wait_result(s,s->video_committed,cancel)))return error;
    }
}
void frontend_session_forget(frontend_session *s,const void *owner)
{
    frontend_session_bind(s,owner,FALSE);
    EnterCriticalSection(&s->io_lock);
    prune(&s->logs,owner,0);
    if(s->owner==owner){
        s->owner=NULL;
        s->pushed=FALSE;
        reset_frame(s);
    }
    SetEvent(s->changed);
    LeaveCriticalSection(&s->io_lock);
}

void frontend_session_cancel(frontend_session *s){if(s && s->stop)SetEvent(s->stop);}
DWORD frontend_session_destroy(frontend_session *s)
{
    if(!s)return 0;
    AcquireSRWLockExclusive(&handler_lock);
    if(root_session==s){
        root_session=NULL;
        SetConsoleCtrlHandler(on_control,FALSE);
    }
    ReleaseSRWLockExclusive(&handler_lock);
    frontend_session_cancel(s);
    if(s->thread){
        if(WaitForSingleObject(s->thread,INFINITE)==WAIT_FAILED)return GetLastError();
        CloseHandle(s->thread);
        s->thread=NULL;
    }
    DWORD error=s->window_error;
    kvm_hotkey_matcher_discard(&s->console_keys.matcher);
    if(s->console_surface && !SetConsoleActiveScreenBuffer(s->console_output))retain_first_error(&error,GetLastError());
    if(!s->parked)retain_first_error(&error,restore_console_palette(s));
    retain_first_error(&error,restore_cursor_shape(s));
    if(s->input_mode_saved && !SetConsoleMode(s->console_input,s->original_input_mode))retain_first_error(&error,GetLastError());
    if(error)return error;
    HANDLE handles[]={s->stop,s->input_ready,s->video_committed,s->changed,s->request,s->done,
        s->control[0],s->control[1],s->console_input,s->console_output,s->logical_surface,s->console_surface};
    for(unsigned i=0;i<ARRAYSIZE(handles);i++)if(handles[i] && handles[i]!=INVALID_HANDLE_VALUE)CloseHandle(handles[i]);
    prune(&s->logs,NULL,0);
    free(s->queue);
    DeleteCriticalSection(&s->transaction);
    DeleteCriticalSection(&s->io_lock);
    free(s);
    return 0;
}
static DWORD initialize(frontend_session *s)
{
    DWORD access=GENERIC_READ|GENERIC_WRITE,share=FILE_SHARE_READ|FILE_SHARE_WRITE;
    s->source=1;
    InitializeCriticalSection(&s->io_lock);
    InitializeCriticalSection(&s->transaction);
    frontend_console_keys_init(&s->console_keys);
    s->console_input=CreateFileW(L"CONIN$",access,share,NULL,OPEN_EXISTING,0,NULL);
    if(s->console_input==INVALID_HANDLE_VALUE || !GetConsoleMode(s->console_input,&s->original_input_mode))return GetLastError();
    s->input_mode_saved=TRUE;
    s->console_output=CreateFileW(L"CONOUT$",access,share,NULL,OPEN_EXISTING,0,NULL);
    CONSOLE_SCREEN_BUFFER_INFO info;
    if(!GetConsoleScreenBufferInfo(s->console_output,&info) ||
       !GetConsoleCursorInfo(s->console_output,&s->original_cursor))return GetLastError();
    s->original_cursor_saved=TRUE;
    s->logical_window=info.srWindow;
    s->attempted_canvas=extent(info.srWindow);
    DWORD status=console_palette(s->console_output,s->original_palette);
    if(status)return status;
    s->original_palette_saved=TRUE;
    if((status=clone_grid(s->console_output,&s->logical_surface)))return status;
    HANDLE *events[]={&s->stop,&s->input_ready,&s->video_committed,&s->changed,&s->request,&s->done,
        &s->control[0],&s->control[1]};
    for(unsigned i=0;i<ARRAYSIZE(events);i++)
        if(!(*events[i]=CreateEventW(NULL,i<3,FALSE,NULL)))return GetLastError();
    AcquireSRWLockExclusive(&handler_lock);
    if(root_session)status=ERROR_ALREADY_EXISTS;
    else if(!SetConsoleCtrlHandler(on_control,TRUE))status=GetLastError();
    else root_session=s;
    ReleaseSRWLockExclusive(&handler_lock);
    if(status)return status;
    s->thread=CreateThread(NULL,0,present,s,0,NULL);
    return s->thread ? 0 : GetLastError();
}
DWORD frontend_session_create(frontend_session **out)
{
    if(!out)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    frontend_session *s=calloc(1,sizeof(*s));
    if(!s)return ERROR_NOT_ENOUGH_MEMORY;
    DWORD error=initialize(s);
    if(error)frontend_session_destroy(s);
    else *out=s;
    return error;
}
