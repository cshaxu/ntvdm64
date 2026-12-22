#include "compat/include/console_activation.h"
#include "compat/include/console_geometry.h"
#include "compat/include/console_title.h"
#include "compat/include/console_file.h"
#include <string.h>
#undef GetConsoleTitleA
#undef SetConsoleTitleA

typedef compat_console_endpoint Endpoint;
DWORD endpoint_call(Endpoint *e,console_io_request *q,console_io_state *out,void *bytes,DWORD capacity)
{
    if(!e)return ERROR_INVALID_STATE;
    EnterCriticalSection(&e->lock);
    console_io_reply a;
    DWORD err=ntcon_worker_exchange(&e->channel,q,&a);
    if(!err && !a.result){
        if(out && q->operation>=CONSOLE_IO_READ_CELLS_A && q->operation<=CONSOLE_IO_WRITE_CELLS_W)
            *out=a.state;
        err=a.error?a.error:ERROR_GEN_FAILURE;
    }
    if(!err && (q->operation==CONSOLE_IO_READ_INPUT || q->operation==CONSOLE_IO_PEEK_INPUT) &&
        (a.state.count>q->state.count || a.bytes!=(uint64_t)a.state.count*sizeof(console_io_input)))
        err=ERROR_INVALID_DATA;
    if(!err && a.bytes>capacity)err=ERROR_INVALID_DATA;
    if(!err){
        if(out)*out=a.state;
        if(a.bytes)memcpy(bytes,a.data,a.bytes);
    }
    LeaveCriticalSection(&e->lock);
    return err;
}
static BOOL result(DWORD status)
{
    SetLastError(status);
    return status==0;
}
static DWORD suspend_io(compat_console_activation *a,BOOL failed)
{
    Endpoint *e=a->endpoint;
    if(e->channel.pipe){
        DWORD err=a->invoke(a->context,CONSOLE_ACTIVATION_CHECK_PAUSE);
        if(err || (!a->release_pending && !failed))return err;
        if(a->release_pending){
            console_io_request q={.operation=CONSOLE_IO_BARRIER};
            err=endpoint_call(e,&q,NULL,NULL,0);
            if(err)return err;
            a->released_pipe=e->channel.pipe;
            a->released_peer=e->channel.peer;
            err=a->invoke(a->context,CONSOLE_ACTIVATION_CLOSE);
            if(!a->released_pipe){
                ntcon_worker_client_dispose(&e->channel);
                DWORD status=a->invoke(a->context,CONSOLE_ACTIVATION_UNBIND_INPUT);
                if(!err)err=status;
            }
            if(err)return err;
        }
    }
    mvdm_softpc_mouse_reset(a->mouse);
    return 0;
}
static DWORD resume_io(compat_console_activation *a)
{
    Endpoint *e=a->endpoint;
    ntcon_worker_client *c=&e->channel;
    if(!c->pipe){
        DWORD status=a->invoke(a->context,CONSOLE_ACTIVATION_OPEN);
        if(status)return status;
        status=ntcon_worker_client_init(c,c->pipe,c->peer,NULL,c->generation);
        c->failure_event=a->failure_event;
        if(status)return status;
    }
    console_io_request q={.operation=CONSOLE_IO_SCREEN_INFO};
    console_io_state screen;
    DWORD err=endpoint_call(e,&q,&screen,NULL,0);
    if(!err){
        int64_t n=(int64_t)screen.bottom-screen.top+1;
        if(n<=0 || n>SHRT_MAX)err=ERROR_INVALID_DATA;
        else {
            q.operation=CONSOLE_IO_PREPARE_TEXT_REGION;
            q.state.width=80;
            q.state.height=ntvdm_console_return_height((SHORT)n);
            err=endpoint_call(e,&q,NULL,NULL,0);
        }
    }
    if(!err)return a->invoke(a->context,CONSOLE_ACTIVATION_BIND_INPUT);
    DWORD rollback=suspend_io(a,TRUE);
    if(rollback)ntcon_worker_client_fail(c,rollback);
    return err;
}
DWORD compat_console_activate(compat_console_activation *a,BOOL active)
{
    EnterCriticalSection(&a->endpoint->lock);
    DWORD status=active?resume_io(a):suspend_io(a,FALSE);
    LeaveCriticalSection(&a->endpoint->lock);
    return status;
}
BOOL ntvdm_console_set_active(BOOL active)
{
    Endpoint *e=compat_console_current();
    return result(e && e->activation?compat_console_activate(e->activation,active):0);
}
int ntvdm_console_window_query(DWORD which,LONG v[4])
{
    Endpoint *e=compat_console_current();
    if(!e)return -1;
    console_io_request q={.operation=CONSOLE_IO_WINDOW_QUERY,.state={.mode=which,.x=v[0],.y=v[1]}};
    console_io_state a;
    if(!result(endpoint_call(e,&q,&a,NULL,0)))return 0;
    v[0]=a.left;v[1]=a.top;v[2]=a.right;v[3]=a.bottom;
    return 1;
}
DWORD compat_console_window_modal(Endpoint *e,BOOL begin,DWORD id)
{
    console_io_request q={.operation=CONSOLE_IO_WINDOW_MODAL,.state={.mode=begin,.count=id}};
    return endpoint_call(e,&q,NULL,NULL,0);
}
HANDLE WINAPI GetConsoleInputWaitHandle(void)
{
    mvdm_mouse_bridge *m=mvdm_softpc_mouse_current();
    return m?m->input_ready:GetStdHandle(STD_INPUT_HANDLE);
}
BOOL WINAPI GetConsoleKeyboardLayoutNameA(LPSTR name)
{
    if(!name)return result(ERROR_INVALID_PARAMETER);
    console_io_request q={.operation=CONSOLE_IO_KEYBOARD_LAYOUT};
    return result(endpoint_call(compat_console_current(),&q,NULL,name,KL_NAMELENGTH));
}
DWORD WINAPI MvdmGetConsoleTitleA(LPSTR title,DWORD n)
{
    Endpoint *e=compat_console_current();
    if(!title && n)return result(ERROR_INVALID_PARAMETER);
    if(!e)return GetConsoleTitleA(title,n);
    console_io_request q={.operation=CONSOLE_IO_GET_TITLE_A,.state={.count=min(n,CONSOLE_IO_TILE_BYTES)}};
    console_io_state reply;
    return result(endpoint_call(e,&q,&reply,title,n))?reply.count:0;
}
BOOL WINAPI MvdmSetConsoleTitleA(LPCSTR title)
{
    Endpoint *e=compat_console_current();
    if(!title)return result(ERROR_INVALID_PARAMETER);
    if(!e)return SetConsoleTitleA(title);
    console_io_request q={.operation=CONSOLE_IO_SET_TITLE_A,.data=(BYTE *)title,.bytes=(DWORD)strlen(title)+1};
    return result(endpoint_call(e,&q,NULL,NULL,0));
}
DWORD ntvdm_console_handle_kind(HANDLE h)
{
    Endpoint *e=compat_console_current();
    if(!e || !h || h==INVALID_HANDLE_VALUE)return 0;
    /* A retired surface can raise STATUS_INVALID_HANDLE during comparison. */
    __try {
        if(CompareObjectHandles(h,e->input_identity))return 1;
        return CompareObjectHandles(h,e->output_identity)?2:0;
    } __except(GetExceptionCode()==0xc0000008u?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){
        SetLastError(ERROR_INVALID_HANDLE);return 0;
    }
}
