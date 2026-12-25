#include "compat/include/console_input.h"
#include "compat/console/console_endpoint_interface.h"
static BOOL compat_console_complete_read(DWORD error,LPDWORD count,DWORD value){
    if(error){SetLastError(error);return FALSE;}
    *count=value;
    return TRUE;
}
BOOL compat_console_read_input(HANDLE source,PINPUT_RECORD records,DWORD limit,LPDWORD count){
    compat_console_io_input batch[5];
    if(compat_console_handle_kind(source)!=1)return compat_console_complete_read(ERROR_INVALID_HANDLE,count,0);
    if(limit>ARRAYSIZE(batch))return compat_console_complete_read(ERROR_INVALID_PARAMETER,count,0);
    compat_console_endpoint *ep=compat_console_current();
    compat_console_io_request request={.operation=COMPAT_CONSOLE_IO_READ_INPUT,.state.count=limit};
    compat_console_io_state state={0};
    DWORD status=compat_console_endpoint_call(ep,&request,&state,batch,limit*sizeof(*batch));
    if(!status && state.input>1)status=ERROR_INVALID_DATA;
    if(!status)InterlockedExchange(&ep->window,state.input);
    for(unsigned i=0;i<state.count && !status;i++){
        if(!compat_console_ntcon_worker_decode_input(&batch[i],&records[i]))status=ERROR_INVALID_DATA;
    }
    if(!status && ep->input_readiness)status=compat_console_input_readiness_ack(ep->input_readiness);
    return compat_console_complete_read(status,count,state.count);
}
BOOL WINAPI WriteConsoleInputVDMW(HANDLE source,PINPUT_RECORD records,DWORD n,LPDWORD count){
    if(!count){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    if(compat_console_handle_kind(source)!=1)return compat_console_complete_read(ERROR_INVALID_HANDLE,count,0);
    compat_console_endpoint *ep=compat_console_current();
    compat_console_io_reply reply={0};
    EnterCriticalSection(&ep->lock);
    DWORD status=compat_console_ntcon_worker_prepend_keys(&ep->channel,records,n,&reply);
    LeaveCriticalSection(&ep->lock);
    if(!status && !reply.result)status=reply.error?reply.error:ERROR_GEN_FAILURE;
    return compat_console_complete_read(status,count,reply.state.count);
}
