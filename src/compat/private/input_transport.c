#include "compat/include/console_endpoint.h"
static BOOL complete_read(DWORD error,LPDWORD count,DWORD value){
    if(error){SetLastError(error);return FALSE;}
    *count=value;
    return TRUE;
}
BOOL ntvdm_console_read_input_tagged(HANDLE source,PINPUT_RECORD records,uint64_t *receipts,DWORD limit,
                                    LPDWORD count,BOOL peek,const uint64_t *live,DWORD n){
    console_io_input batch[5];
    if(ntvdm_console_handle_kind(source)!=1)return complete_read(ERROR_INVALID_HANDLE,count,0);
    if(limit>ARRAYSIZE(batch) || n>CONSOLE_IO_INPUT_LIVE_CAPACITY)return complete_read(ERROR_INVALID_PARAMETER,count,0);
    compat_console_endpoint *ep=compat_console_current();
    console_io_request request={.operation=peek?CONSOLE_IO_PEEK_INPUT:CONSOLE_IO_READ_INPUT,.bytes=n*sizeof(*live),
        .state={.mode=receipts?CONSOLE_IO_INPUT_RETURNABLE:0,.count=limit},.data=(BYTE *)live};
    console_io_state state={0};
    DWORD status=endpoint_call(ep,&request,&state,batch,limit*sizeof(*batch));
    if(!status && (state.count>limit || state.input>1))status=ERROR_INVALID_DATA;
    if(!status)InterlockedExchange(&ep->window,state.input);
    for(unsigned i=0;i<state.count && !status;i++){
        if(!ntcon_worker_decode_input(&batch[i],&records[i]))status=ERROR_INVALID_DATA;
        if(receipts)memcpy(receipts+i,&batch[i].receipt_low,sizeof *receipts);
    }
    if(!status && (!peek || !state.count) && ep->input_readiness)status=compat_input_readiness_ack(ep->input_readiness);
    return complete_read(status,count,state.count);
}
BOOL ntvdm_console_prepend_keys_tagged(HANDLE source,PINPUT_RECORD records,const uint64_t *receipts,DWORD n,LPDWORD count){
    if(ntvdm_console_handle_kind(source)!=1)return complete_read(ERROR_INVALID_HANDLE,count,0);
    compat_console_endpoint *ep=compat_console_current();
    console_io_reply reply={0};
    EnterCriticalSection(&ep->lock);
    DWORD status=ntcon_worker_prepend_keys_tagged(&ep->channel,records,receipts,n,&reply);
    LeaveCriticalSection(&ep->lock);
    if(!status && !reply.result)status=reply.error?reply.error:ERROR_GEN_FAILURE;
    return complete_read(status,count,reply.state.count);
}
