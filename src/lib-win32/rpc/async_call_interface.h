#pragma once
#include <windows.h>
#include <rpc.h>
#include <rpcasync.h>

static __inline DWORD lib_win32_rpc_remaining_ms(ULONGLONG deadline)
{
    if(!deadline)return INFINITE;
    ULONGLONG now=GetTickCount64();
    return deadline<=now ? 0 : (DWORD)min(deadline-now,INFINITE-1);
}

static __inline DWORD lib_win32_rpc_begin_async(RPC_ASYNC_STATE *call)
{
    DWORD status=RpcAsyncInitializeHandle(call,sizeof(*call));
    if(status)return status;
    call->NotificationType=RpcNotificationTypeEvent;
    call->u.hEvent=CreateEventW(NULL,TRUE,FALSE,NULL);
    return call->u.hEvent ? 0 : GetLastError();
}

/* A stub exception skips completion. Otherwise retain the marshalling buffers
 * through notification and CompleteCall even when cancellation fails. */
static __inline DWORD lib_win32_rpc_finish_async(RPC_ASYNC_STATE *call,DWORD error,
    HANDLE stop,DWORD timeout,DWORD *reply)
{
    HANDLE event=call->u.hEvent;
    if(!error){
        HANDLE handles[]={stop,event};
        DWORD wait=stop ? WaitForMultipleObjects(2,handles,FALSE,timeout)
                        : WaitForSingleObject(event,timeout);
        if(wait!=WAIT_OBJECT_0+(stop ? 1u : 0u)){
            error=wait==WAIT_FAILED ? GetLastError() :
                wait==WAIT_TIMEOUT ? ERROR_TIMEOUT : ERROR_OPERATION_ABORTED;
            DWORD cancel=RpcAsyncCancelCall(call,TRUE);
            if(cancel)error=cancel;
            if(WaitForSingleObject(event,INFINITE)!=WAIT_OBJECT_0)
                RaiseFailFastException(NULL,NULL,0);
        }
        DWORD status=RpcAsyncCompleteCall(call,reply);
        if(!error)error=status;
    }
    CloseHandle(event);
    return error;
}

static __inline DWORD lib_win32_rpc_end_async(RPC_ASYNC_STATE *call,DWORD error,HANDLE stop,DWORD timeout)
{
    DWORD reply=ERROR_INVALID_STATE;
    error=lib_win32_rpc_finish_async(call,error,stop,timeout,&reply);
    return error ? error : reply;
}
