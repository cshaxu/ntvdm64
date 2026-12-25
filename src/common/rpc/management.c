#include "management_interface.h"
#include "call_interface.h"
#include "common/protocol/version_interface.h"

static unsigned char common_rpc_application[APP_VERSION_BYTES]=APP_VERSION;
#define COMMON_RPC_REPORTER(c) (c)->binding,(c)->process,APP_PROTOCOL_VERSION,common_rpc_application
static BOOL common_rpc_available(const common_rpc_management *c)
{ return c && c->process && c->binding; }

DWORD common_rpc_task_snapshot(const common_rpc_management *c,ULONG *count,DTASKMGR_WORKER **records)
{
    DWORD error;
    if(!count || !records)return ERROR_INVALID_PARAMETER;
    *count=0;
    *records=NULL;
    if(!common_rpc_available(c))return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC(error,Client_TaskSnapshot,COMMON_RPC_REPORTER(c),count,records);
    if(error) {
        MIDL_user_free(*records);
        *records=NULL;
        *count=0;
    }
    return error;
}
DWORD common_rpc_worker_task_trace(const common_rpc_management *c,const DTASKMGR_KEY *key,
    ULONG *coverage,ULONG *count,WORKER_TRACE_NODE **nodes)
{
    DWORD error;
    if(!coverage || !count || !nodes)return ERROR_INVALID_PARAMETER;
    *coverage=*count=0;
    *nodes=NULL;
    if(!key)return ERROR_INVALID_PARAMETER;
    if(!common_rpc_available(c))return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC(error,Client_WorkerTaskTrace,COMMON_RPC_REPORTER(c),(DTASKMGR_KEY *)key,coverage,count,nodes);
    if(error) {
        MIDL_user_free(*nodes);
        *nodes=NULL;
        *coverage=*count=0;
    }
    return error;
}
DWORD common_rpc_close_management_node(const common_rpc_management *c,const DTASKMGR_KEY *key)
{
    DWORD error;
    if(!key)return ERROR_INVALID_PARAMETER;
    if(!common_rpc_available(c))return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC(error,Client_CloseManagementNode,COMMON_RPC_REPORTER(c),(DTASKMGR_KEY *)key);
    return error;
}
DWORD common_rpc_observe_native_creation_bounded(const common_rpc_management *c,HANDLE child,DWORD flags)
{
    DWORD error;
    if(!common_rpc_available(c) || !child)return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC_WAIT(error,NULL,250,Client_ObserveNativeCreationAsync,COMMON_RPC_REPORTER(c),child,flags);
    return error;
}
