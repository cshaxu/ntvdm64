#include "compat/console/console_activation_interface.h"
#include "compat/console/console_title_interface.h"
#include "compat/console/console_file_interface.h"
#undef GetConsoleTitleA
#undef SetConsoleTitleA
typedef compat_console_endpoint compat_console_console;
typedef compat_console_activation compat_console_binding;

DWORD compat_console_endpoint_call(compat_console_console *ep,compat_console_io_request *request,compat_console_io_state *state,void *dest,DWORD limit){
    if(!ep)return ERROR_INVALID_STATE;
    compat_console_io_reply reply;
    DWORD op=request->operation;
    EnterCriticalSection(&ep->lock);
    DWORD status=compat_console_ntcon_worker_exchange(&ep->channel,request,&reply);
    if(!status){
        if(!reply.result){
            if(state && op>=COMPAT_CONSOLE_IO_READ_CELLS_A && op<=COMPAT_CONSOLE_IO_WRITE_CELLS_W)*state=reply.state;
            status=reply.error?reply.error:ERROR_GEN_FAILURE;
        }else if(reply.bytes>limit || (op==COMPAT_CONSOLE_IO_READ_INPUT &&
                 (reply.state.count>request->state.count || reply.bytes!=(uint64_t)reply.state.count*sizeof(compat_console_io_input)))){
            status=ERROR_INVALID_DATA;
        }else{
            if(state)*state=reply.state;
            if(reply.bytes)memcpy(dest,reply.data,reply.bytes);
        }
    }
    LeaveCriticalSection(&ep->lock);
    return status;
}
static BOOL compat_console_outcome(DWORD status){SetLastError(status);return status==ERROR_SUCCESS;}
static DWORD compat_console_pause_channel(compat_console_binding *b,BOOL rollback){
    compat_console_ntcon_worker_client *client=&b->endpoint->channel;
    if(client->pipe){
        DWORD status=b->invoke(b->context,COMPAT_CONSOLE_ACTIVATION_CHECK_PAUSE);
        if(status || !(rollback || b->release_pending))return status;
        if(b->release_pending){
            compat_console_io_state *dos=&b->endpoint->dos;
            compat_console_io_request barrier={.operation=COMPAT_CONSOLE_IO_BARRIER,.state={.width=dos->width,.height=dos->height,
                .x=dos->x,.y=dos->y,.cursor_size=dos->cursor_size,.cursor_visible=dos->cursor_visible}};
            status=compat_console_endpoint_call(b->endpoint,&barrier,NULL,NULL,0);
            if(status)return status;
            b->released_peer=client->peer;b->released_pipe=client->pipe;
            status=b->invoke(b->context,COMPAT_CONSOLE_ACTIVATION_CLOSE);
            if(!b->released_pipe){
                compat_console_ntcon_worker_client_dispose(client);
                DWORD cleanup=b->invoke(b->context,COMPAT_CONSOLE_ACTIVATION_UNBIND_INPUT);
                if(!status)status=cleanup;
            }
            if(status)return status;
        }
    }
    compat_console_softpc_mouse_reset(b->mouse);
    return 0;
}
static DWORD compat_console_activate_channel(compat_console_binding *b){
    compat_console_ntcon_worker_client *client=&b->endpoint->channel;
    if(!client->pipe){
        DWORD status=b->invoke(b->context,COMPAT_CONSOLE_ACTIVATION_OPEN);
        if(status)return status;
        status=compat_console_ntcon_worker_client_init(client,client->pipe,client->peer,NULL,client->generation);
        client->failure_event=b->failure_event;
        if(status)return status;
    }
    compat_console_console *ep=b->endpoint;
    compat_console_io_request req={.operation=COMPAT_CONSOLE_IO_DOS_SNAPSHOT};
    compat_console_io_reply reply;
    DWORD status=compat_console_ntcon_worker_exchange(client,&req,&reply);
    if(!status && !reply.result)status=reply.error?reply.error:ERROR_GEN_FAILURE;
    if(!status){
        int h=reply.state.height;
        if(reply.state.width!=80 || h<1 || h>50 || reply.bytes!=COMPAT_CONSOLE_DOS_SNAPSHOT_BYTES(h))status=ERROR_INVALID_DATA;
        else{
            memcpy(&ep->inherited,reply.data,reply.bytes);
            ep->dos=reply.state;
            ep->first_row=0;ep->inherited_rows=(SHORT)h;
            InterlockedExchange(&ep->window,ep->dos.pointer_x);
        }
    }
    if(!status)return b->invoke(b->context,COMPAT_CONSOLE_ACTIVATION_BIND_INPUT);
    DWORD failed=compat_console_pause_channel(b,TRUE);
    if(failed)compat_console_ntcon_worker_client_fail(client,failed);
    return status;
}
DWORD compat_console_activate(compat_console_binding *b,BOOL enable){
    EnterCriticalSection(&b->endpoint->lock);
    DWORD status=enable?compat_console_activate_channel(b):compat_console_pause_channel(b,FALSE);
    LeaveCriticalSection(&b->endpoint->lock);
    return status;
}
BOOL ntvdm_console_set_active(BOOL enabled){
    compat_console_console *ep=compat_console_current();
    return compat_console_outcome(ep && ep->activation?compat_console_activate(ep->activation,enabled):0);
}
DWORD compat_console_window_modal(compat_console_console *ep,BOOL enter,DWORD id){
    compat_console_io_request req={.operation=COMPAT_CONSOLE_IO_WINDOW_MODAL,.state={.count=id,.mode=enter}};
    return compat_console_endpoint_call(ep,&req,NULL,NULL,0);
}
HANDLE WINAPI GetConsoleInputWaitHandle(void){
    mvdm_mouse_bridge *mouse=mvdm_softpc_mouse_current();
    return mouse?mouse->input_ready:GetStdHandle(STD_INPUT_HANDLE);
}
BOOL WINAPI GetConsoleKeyboardLayoutNameA(LPSTR dest){
    compat_console_console *ep=compat_console_current();
    if(!dest || !ep)return compat_console_outcome(!dest?ERROR_INVALID_PARAMETER:ERROR_INVALID_STATE);
    if(ep->inherited.layout_error)return compat_console_outcome(ep->inherited.layout_error);
    memcpy(dest,ep->inherited.layout,KL_NAMELENGTH);
    return TRUE;
}
DWORD WINAPI MvdmGetConsoleTitleA(LPSTR dest,DWORD limit){
    if(limit && !dest)return compat_console_outcome(ERROR_INVALID_PARAMETER);
    compat_console_console *ep=compat_console_current();
    if(!ep)return GetConsoleTitleA(dest,limit);
    compat_console_io_state state;
    compat_console_io_request req={.operation=COMPAT_CONSOLE_IO_GET_TITLE_A,.state={.count=min(limit,COMPAT_CONSOLE_IO_TILE_BYTES)}};
    if(!compat_console_outcome(compat_console_endpoint_call(ep,&req,&state,dest,limit)))return 0;
    return state.count;
}
BOOL WINAPI MvdmSetConsoleTitleA(LPCSTR value){
    if(!value)return compat_console_outcome(ERROR_INVALID_PARAMETER);
    compat_console_console *ep=compat_console_current();
    if(!ep)return SetConsoleTitleA(value);
    compat_console_io_request req={.operation=COMPAT_CONSOLE_IO_SET_TITLE_A,.bytes=1+(DWORD)strlen(value),.data=(BYTE *)value};
    return compat_console_outcome(compat_console_endpoint_call(ep,&req,NULL,NULL,0));
}
DWORD compat_console_handle_kind(HANDLE handle){
    compat_console_console *ep=compat_console_current();
    if(!handle || handle==INVALID_HANDLE_VALUE || !ep)return 0;
    __try{
        return CompareObjectHandles(handle,ep->input_identity)?1:CompareObjectHandles(handle,ep->output_identity)?2:0;
    }__except(GetExceptionCode()==0xc0000008u?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){
        SetLastError(ERROR_INVALID_HANDLE);return 0;
    }
}
