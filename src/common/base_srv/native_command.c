#include "base_rpc_client_internal.h"
#include "common/codec/native_launch.h"

DWORD OpenNtBaseClientSubmitNativeRequest(DWORD kind,HANDLE frontend,VDM_NATIVE *launch,
    HANDLE *target,HANDLE *receipt,DWORD *request)
{
    if (!target || !receipt || !request) return ERROR_INVALID_PARAMETER;
    DWORD status;
    *target=*receipt=NULL;
    *request=0;
    if (kind!=OPENNT_BASE_NATIVE_REQUEST_LAUNCH && kind!=OPENNT_BASE_NATIVE_REQUEST_PARENT_RESUME)
        return OpenNtBaseClientFailure(ERROR_INVALID_PARAMETER);
    BASE_CALL(status,Client_SubmitNativeRequest,
        kind,frontend,launch,target,receipt,request);
    if (status) {
        common_rpc_discard(target);
        common_rpc_discard(receipt);
        *request=0;
    }
    return status;
}

/* A valid reply can contain a consumed exit code even with an I/O error.
 * Only transport failures invalidate the code. Never replay consumption. */
DWORD OpenNtBaseClientFinishNativeRequest(DWORD request,DWORD *code,DWORD *completed)
{
    if (!code || !completed) return ERROR_INVALID_PARAMETER;
    *code=*completed=0;
    DWORD error=OpenNtBaseClientFailure(0),reply=ERROR_INVALID_STATE;
    if (error) return error;
    if (!request) return ERROR_INVALID_PARAMETER;
    common_rpc_connection peer=OpenNtBaseClientControlConnection(NULL);
    if (!common_rpc_connected(&peer)) return OpenNtBaseClientFailure(ERROR_INVALID_STATE);
    RPC_ASYNC_STATE rpc;
    error=common_rpc_begin_async(&rpc);
    if (error) return error;
    COMMON_RPC_TRY(error,Client_FinishNativeRequest(&rpc,COMMON_RPC_PEER(&peer),request,code,completed));
    error=common_rpc_finish_async(&rpc,error,NULL,INFINITE,&reply);
    if (!error && *completed>1) error=ERROR_INVALID_DATA;
    if (error) *code=*completed=0;
    return OpenNtBaseClientFailure(error ? error : reply);
}

DWORD OpenNtBaseClientGetNextNativeCommand(VDM_NATIVE *launch,HANDLE *caller,HANDLE *execution,
    HANDLE *frontend,DWORD *request,DWORD *generation)
{
    if (!launch || !caller || !execution || !frontend || !request || !generation)
        return ERROR_INVALID_PARAMETER;
    common_rpc_connection peer=OpenNtBaseClientControlConnection(NULL);
    DWORD status=ERROR_INVALID_STATE;
    ZeroMemory(launch,sizeof(*launch));
    *caller=*execution=*frontend=NULL;
    if (common_rpc_connected(&peer)) {
        COMMON_RPC_TRY(status,status=Client_GetNextNativeCommand(COMMON_RPC_PEER(&peer),
            launch,caller,execution,frontend,request,generation));
        if (!status) return ERROR_SUCCESS;
        common_rpc_discard(caller);
        common_rpc_discard(execution);
        common_rpc_discard(frontend);
    }
    ZeroMemory(launch,sizeof(*launch));
    *request=*generation=0;
    return status;
}
DWORD OpenNtBaseClientNativeStartupResult(DWORD generation,DWORD request,DWORD status,HANDLE target,HANDLE receipt)
{
    BASE_RETURN(Client_NativeStartupResult,generation,request,status,target,receipt);
}
DWORD OpenNtBaseClientCompleteNativeRequest(DWORD request,DWORD code,DWORD error,DWORD flags)
{
    BASE_RETURN(Client_CompleteWorkerChannel,request,code,error,flags);
}
