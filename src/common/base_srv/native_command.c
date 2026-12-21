/* Project-added copied native-control RPC client, extracted from BaseClient's
 * standalone adapter. Original DOS/WOW command and receipt state stays there. */
#include "base_rpc_client_internal.h"
#include "common/codec/native_launch.h"
#include "common/protocol/frontend_lifecycle.h"

DWORD OpenNtBaseClientGetNextNativeCommand(DWORD capacity,
    BYTE *payload,DWORD *bytes,HANDLE *caller_process,HANDLE *execution,
    HANDLE *frontend,DWORD *request,DWORD *caller_generation)
{
    common_rpc_connection state=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    if(!bytes || !payload || !capacity || capacity>NATIVE_LAUNCH_MAX_BYTES ||
        !caller_process || !execution || !frontend || !request || !caller_generation)
        return ERROR_INVALID_PARAMETER;
    *bytes=*request=*caller_generation=0;
    *caller_process=*execution=*frontend=NULL;
    if(!common_rpc_connected(&state))return ERROR_INVALID_STATE;
    COMMON_RPC_TRY(error,error=Client_GetNextNativeCommand(COMMON_RPC_PEER(&state),
        capacity,payload,bytes,caller_process,execution,frontend,
            request,caller_generation));
    if(error) {
        common_rpc_discard(caller_process);
        common_rpc_discard(execution);
        common_rpc_discard(frontend);
        *bytes=*request=*caller_generation=0;
    }
    return error;
}

DWORD OpenNtBaseClientNativeStartupResult(DWORD caller_generation,DWORD request,DWORD status,HANDLE target,HANDLE receipt)
{
    common_rpc_connection state=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    BASE_CALL(error,state,Client_NativeStartupResult,
        caller_generation,request,status,target,receipt);
    return error;
}

DWORD OpenNtBaseClientCompleteNativeRequest(DWORD request,DWORD exit_code,DWORD io_error,DWORD io_flags)
{
    common_rpc_connection state=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    BASE_CALL(error,state,Client_CompleteWorkerChannel,
        request,exit_code,io_error,io_flags);
    return error;
}

DWORD OpenNtBaseClientSubmitNativeRequest(DWORD operation,HANDLE frontend,
    DWORD bytes,BYTE *payload,HANDLE *target,HANDLE *receipt,DWORD *request)
{
    common_rpc_connection state=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    if(!target || !receipt || !request)return ERROR_INVALID_PARAMETER;
    *target=*receipt=NULL;*request=0;
    if(operation!=OPENNT_BASE_NATIVE_REQUEST_LAUNCH && operation!=OPENNT_BASE_NATIVE_REQUEST_PARENT_RESUME)
        return OpenNtBaseClientFailure(ERROR_INVALID_PARAMETER);
    BASE_CALL(error,state,Client_SubmitNativeRequest,
        operation,frontend,bytes,payload,target,receipt,request);
    if(error) {
        common_rpc_discard(target);
        common_rpc_discard(receipt);
        *request=0;
    }
    return error;
}

DWORD OpenNtBaseClientFinishNativeRequest(DWORD request,
    DWORD *exit_code,DWORD *target_completed)
{
    RPC_ASYNC_STATE async;
    common_rpc_connection state=OpenNtBaseClientControlConnection(NULL);
    DWORD error,reply=ERROR_INVALID_STATE;
    if(!exit_code || !target_completed)return ERROR_INVALID_PARAMETER;
    *exit_code=*target_completed=0;
    error=OpenNtBaseClientFailure(0);if(error)return error;
    if(!request)return ERROR_INVALID_PARAMETER;
    if(!common_rpc_connected(&state))return OpenNtBaseClientFailure(ERROR_INVALID_STATE);
    error=common_rpc_begin_async(&async);if(error)return error;
    COMMON_RPC_TRY(error,Client_FinishNativeRequest(&async,COMMON_RPC_PEER(&state),
        request,exit_code,target_completed));
    error=common_rpc_finish_async(&async,error,NULL,INFINITE,&reply);
    /* A real application-error reply can still carry a consumed exit result.
     * Only failed transport invalidates those outputs. Never replay consumption. */
    if(!error && *target_completed>1)error=ERROR_INVALID_DATA;
    if(error)*exit_code=*target_completed=0;
    return OpenNtBaseClientFailure(error ? error : reply);
}
