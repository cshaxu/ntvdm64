#include "management.h"
#include "common/protocol/version.h"
#include "common/rpc/call.h"

/* NTMON and hooks authenticate on each call without a registered connection. */
static unsigned char application[APP_VERSION_BYTES]=APP_VERSION;
#define MANAGE(status,s,stub,...) do { \
    if(!(s) || !(s)->binding || !(s)->process) return ERROR_INVALID_STATE; \
    COMMON_RPC_ASYNC(status,stub,(s)->binding,(s)->process,APP_PROTOCOL_VERSION,application,__VA_ARGS__); \
} while(0)

DWORD common_rpc_observe_native_creation_bounded(const common_rpc_management *s,HANDLE child,
    DWORD flags,uint64_t *node)
{
    if(!node)return ERROR_INVALID_PARAMETER;
    *node=0;
    if(!child)return ERROR_INVALID_STATE;
    hyper id=0;
    DWORD error;
    MANAGE(error,s,Client_ObserveNativeCreationAsync,child,flags,&id);
    if(!error)*node=id;
    return error;
}

DWORD common_rpc_close_management_node(const common_rpc_management *s,const DTASKMGR_KEY *key)
{
    DWORD error;
    if(!key)return ERROR_INVALID_PARAMETER;
    MANAGE(error,s,Client_CloseManagementNode,(DTASKMGR_KEY *)key);
    return error;
}

DWORD common_rpc_worker_task_trace(const common_rpc_management *s,const DTASKMGR_KEY *key,
    ULONG *coverage,ULONG *count,WORKER_TRACE_NODE **items)
{
    if(!coverage || !count || !items)return ERROR_INVALID_PARAMETER;
    *coverage=*count=0;
    *items=NULL;
    if(!key)return ERROR_INVALID_PARAMETER;
    DWORD error;
    MANAGE(error,s,Client_WorkerTaskTrace,(DTASKMGR_KEY *)key,coverage,count,items);
    if(error) {
        MIDL_user_free(*items);
        *items=NULL;
        *count=*coverage=0;
    }
    return error;
}

DWORD common_rpc_task_snapshot(const common_rpc_management *s,ULONG *count,DTASKMGR_WORKER **items)
{
    if(!count || !items)return ERROR_INVALID_PARAMETER;
    *count=0;
    *items=NULL;
    DWORD error;
    MANAGE(error,s,Client_TaskSnapshot,count,items);
    if(error) {
        MIDL_user_free(*items);
        *items=NULL;
        *count=0;
    }
    return error;
}
