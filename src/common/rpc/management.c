/* Existing project management exchanges, not original VDM record policy. */
#include "management.h"
#include "common/protocol/version.h"
#include "common/rpc/call.h"
#include "common/protocol/frontend_lifecycle.h"

static const unsigned char app_version[APP_VERSION_BYTES]=APP_VERSION;

DWORD common_rpc_observe_native_creation_bounded(const common_rpc_management *state,HANDLE child,
    DWORD flags,uint64_t *node)
{
    hyper identity=0;DWORD error;
    if(!node)return ERROR_INVALID_PARAMETER;
    *node=0;
    if(!state || !state->binding || !state->process || !child)return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC(error,Client_ObserveNativeCreationAsync,state->binding,state->process,APP_PROTOCOL_VERSION,
            (unsigned char *)app_version,child,flags,&identity);
    if(!error)*node=(uint64_t)identity;
    return error;
}

DWORD common_rpc_worker_task_trace(const common_rpc_management *state,const DTASKMGR_KEY *key,
    ULONG *coverage,ULONG *count,WORKER_TRACE_NODE **items)
{
    DWORD error;
    ULONG flags=0,actual=0;
    WORKER_TRACE_NODE *result=NULL;
    if(!coverage || !count || !items)return ERROR_INVALID_PARAMETER;
    *coverage=0;*count=0;*items=NULL;
    if(!key)return ERROR_INVALID_PARAMETER;
    if(!state || !state->binding || !state->process)return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC(error,Client_WorkerTaskTrace,state->binding,state->process,APP_PROTOCOL_VERSION,
            (unsigned char *)app_version,(DTASKMGR_KEY *)key,&flags,&actual,&result);
    if(error){if(result)MIDL_user_free(result);return error;}
    *coverage=flags;*count=actual;*items=result;
    return ERROR_SUCCESS;
}

DWORD common_rpc_task_snapshot(const common_rpc_management *state,
    ULONG *count,DTASKMGR_WORKER **items)
{
    ULONG result_count=0;
    DTASKMGR_WORKER *result=NULL;
    DWORD error;
    if (!count || !items) return ERROR_INVALID_PARAMETER;
    *count=0;*items=NULL;
    if (!state || !state->binding || !state->process) return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC(error,Client_TaskSnapshot,state->binding,state->process,APP_PROTOCOL_VERSION,
            (unsigned char *)app_version,&result_count,&result);
    if (error) {
        if (result) MIDL_user_free(result);
        return error;
    }
    *count=result_count;*items=result;
    return ERROR_SUCCESS;
}

DWORD common_rpc_close_management_node(const common_rpc_management *state,const DTASKMGR_KEY *key)
{
    DWORD error;
    if (!state || !state->binding || !state->process) return ERROR_INVALID_STATE;
    if(!key)return ERROR_INVALID_PARAMETER;
    COMMON_RPC_ASYNC(error,Client_CloseManagementNode,state->binding,state->process,APP_PROTOCOL_VERSION,
            (unsigned char *)app_version,(DTASKMGR_KEY *)key);
    return error;
}
