#include "compat/include/console_activation.h"
#include "compat/include/console_title.h"
#include "compat/include/console_file.h"
#undef GetConsoleTitleA
#undef SetConsoleTitleA
typedef compat_console_endpoint Console;
typedef compat_console_activation Binding;

DWORD endpoint_call(Console *ep,console_io_request *request,console_io_state *state,void *dest,DWORD limit){
    if(!ep)return ERROR_INVALID_STATE;
    console_io_reply reply;
    DWORD op=request->operation;
    EnterCriticalSection(&ep->lock);
    DWORD status=ntcon_worker_exchange(&ep->channel,request,&reply);
    if(!status){
        if(!reply.result){
            if(state && op>=CONSOLE_IO_READ_CELLS_A && op<=CONSOLE_IO_WRITE_CELLS_W)*state=reply.state;
            status=reply.error?reply.error:ERROR_GEN_FAILURE;
        }else if(reply.bytes>limit || ((op==CONSOLE_IO_READ_INPUT || op==CONSOLE_IO_PEEK_INPUT) &&
                 (reply.state.count>request->state.count || reply.bytes!=(uint64_t)reply.state.count*sizeof(console_io_input)))){
            status=ERROR_INVALID_DATA;
        }else{
            if(state)*state=reply.state;
            if(reply.bytes)memcpy(dest,reply.data,reply.bytes);
        }
    }
    LeaveCriticalSection(&ep->lock);
    return status;
}
static BOOL outcome(DWORD status){SetLastError(status);return status==ERROR_SUCCESS;}
static DWORD pause_channel(Binding *b,BOOL rollback){
    ntcon_worker_client *client=&b->endpoint->channel;
    if(client->pipe){
        DWORD status=b->invoke(b->context,CONSOLE_ACTIVATION_CHECK_PAUSE);
        if(status || !(rollback || b->release_pending))return status;
        if(b->release_pending){
            console_io_state *dos=&b->endpoint->dos;
            console_io_request barrier={.operation=CONSOLE_IO_BARRIER,.state={.width=dos->width,.height=dos->height,
                .x=dos->x,.y=dos->y,.cursor_size=dos->cursor_size,.cursor_visible=dos->cursor_visible}};
            status=endpoint_call(b->endpoint,&barrier,NULL,NULL,0);
            if(status)return status;
            b->released_peer=client->peer;b->released_pipe=client->pipe;
            status=b->invoke(b->context,CONSOLE_ACTIVATION_CLOSE);
            if(!b->released_pipe){
                ntcon_worker_client_dispose(client);
                DWORD cleanup=b->invoke(b->context,CONSOLE_ACTIVATION_UNBIND_INPUT);
                if(!status)status=cleanup;
            }
            if(status)return status;
        }
    }
    mvdm_softpc_mouse_reset(b->mouse);
    return 0;
}
static DWORD activate_channel(Binding *b){
    ntcon_worker_client *client=&b->endpoint->channel;
    if(!client->pipe){
        DWORD status=b->invoke(b->context,CONSOLE_ACTIVATION_OPEN);
        if(status)return status;
        status=ntcon_worker_client_init(client,client->pipe,client->peer,NULL,client->generation);
        client->failure_event=b->failure_event;
        if(status)return status;
    }
    Console *ep=b->endpoint;
    console_io_request req={.operation=CONSOLE_IO_SNAPSHOT_BEGIN,.state={.width=80}};
    console_io_state start,end;
    DWORD status=endpoint_call(ep,&req,&start,NULL,0);
    if(!status){
        if(start.width!=80 || start.height<1 || start.height>50)status=ERROR_INVALID_DATA;
        else{
            console_io_request read={.operation=CONSOLE_IO_READ_CELLS_A,
                .state={.width=80,.height=start.height,.right=79,.bottom=start.height-1}};
            console_io_reply reply;
            status=ntcon_worker_exchange(client,&read,&reply);
            if(!status && !reply.result)status=reply.error?reply.error:ERROR_GEN_FAILURE;
            if(!status && reply.bytes!=80*start.height*sizeof(CHAR_INFO))status=ERROR_INVALID_DATA;
            if(!status)memcpy(ep->inherited,reply.data,reply.bytes);
        }
        req.operation=CONSOLE_IO_SNAPSHOT_END;
        DWORD close=endpoint_call(ep,&req,&end,NULL,0);
        if(!status)status=close;
        if(!status && memcmp(&start,&end,sizeof start))status=ERROR_RETRY;
        if(!status){
            ep->dos=start;
            ep->first_row=0;ep->inherited_rows=(SHORT)start.height;
            InterlockedExchange(&ep->window,start.pointer_x);
        }
    }
    if(!status)return b->invoke(b->context,CONSOLE_ACTIVATION_BIND_INPUT);
    DWORD failed=pause_channel(b,TRUE);
    if(failed)ntcon_worker_client_fail(client,failed);
    return status;
}
DWORD compat_console_activate(Binding *b,BOOL enable){
    EnterCriticalSection(&b->endpoint->lock);
    DWORD status=enable?activate_channel(b):pause_channel(b,FALSE);
    LeaveCriticalSection(&b->endpoint->lock);
    return status;
}
BOOL ntvdm_console_set_active(BOOL enabled){
    Console *ep=compat_console_current();
    return outcome(ep && ep->activation?compat_console_activate(ep->activation,enabled):0);
}
int ntvdm_console_window_query(DWORD op,LONG data[4]){
    Console *ep=compat_console_current();
    if(!ep)return -1;
    console_io_request req={.operation=CONSOLE_IO_WINDOW_QUERY,.state={.x=data[0],.y=data[1],.mode=op}};
    console_io_state answer;
    if(!outcome(endpoint_call(ep,&req,&answer,NULL,0)))return 0;
    data[0]=answer.left;data[1]=answer.top;data[2]=answer.right;data[3]=answer.bottom;
    return 1;
}
DWORD compat_console_window_modal(Console *ep,BOOL enter,DWORD id){
    console_io_request req={.operation=CONSOLE_IO_WINDOW_MODAL,.state={.count=id,.mode=enter}};
    return endpoint_call(ep,&req,NULL,NULL,0);
}
HANDLE WINAPI GetConsoleInputWaitHandle(void){
    mvdm_mouse_bridge *mouse=mvdm_softpc_mouse_current();
    return mouse?mouse->input_ready:GetStdHandle(STD_INPUT_HANDLE);
}
BOOL WINAPI GetConsoleKeyboardLayoutNameA(LPSTR dest){
    console_io_request req={.operation=CONSOLE_IO_KEYBOARD_LAYOUT};
    return outcome(dest?endpoint_call(compat_console_current(),&req,NULL,dest,KL_NAMELENGTH):ERROR_INVALID_PARAMETER);
}
DWORD WINAPI MvdmGetConsoleTitleA(LPSTR dest,DWORD limit){
    if(limit && !dest)return outcome(ERROR_INVALID_PARAMETER);
    Console *ep=compat_console_current();
    if(!ep)return GetConsoleTitleA(dest,limit);
    console_io_state state;
    console_io_request req={.operation=CONSOLE_IO_GET_TITLE_A,.state={.count=min(limit,CONSOLE_IO_TILE_BYTES)}};
    if(!outcome(endpoint_call(ep,&req,&state,dest,limit)))return 0;
    return state.count;
}
BOOL WINAPI MvdmSetConsoleTitleA(LPCSTR value){
    if(!value)return outcome(ERROR_INVALID_PARAMETER);
    Console *ep=compat_console_current();
    if(!ep)return SetConsoleTitleA(value);
    console_io_request req={.operation=CONSOLE_IO_SET_TITLE_A,.bytes=1+(DWORD)strlen(value),.data=(BYTE *)value};
    return outcome(endpoint_call(ep,&req,NULL,NULL,0));
}
DWORD ntvdm_console_handle_kind(HANDLE handle){
    Console *ep=compat_console_current();
    if(!handle || handle==INVALID_HANDLE_VALUE || !ep)return 0;
    __try{
        return CompareObjectHandles(handle,ep->input_identity)?1:CompareObjectHandles(handle,ep->output_identity)?2:0;
    }__except(GetExceptionCode()==0xc0000008u?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){
        SetLastError(ERROR_INVALID_HANDLE);return 0;
    }
}
