#include "management.h"
#include "call.h"
#include "common/protocol/version.h"

static unsigned char application[APP_VERSION_BYTES]=APP_VERSION;
#define REPORTER(c) (c)->binding,(c)->process,APP_PROTOCOL_VERSION,application
static BOOL available(const common_rpc_management *c)
{ return c && c->process && c->binding; }

DWORD common_rpc_task_snapshot(const common_rpc_management *c,ULONG *count,DTASKMGR_WORKER **records)
{
    DWORD error;
    if(!count || !records)return ERROR_INVALID_PARAMETER;
    *count=0;
    *records=NULL;
    if(!available(c))return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC(error,Client_TaskSnapshot,REPORTER(c),count,records);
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
    if(!available(c))return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC(error,Client_WorkerTaskTrace,REPORTER(c),(DTASKMGR_KEY *)key,coverage,count,nodes);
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
    if(!available(c))return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC(error,Client_CloseManagementNode,REPORTER(c),(DTASKMGR_KEY *)key);
    return error;
}
DWORD common_rpc_observe_native_creation_bounded(const common_rpc_management *c,HANDLE child,DWORD flags,uint64_t *node)
{
    DWORD error;
    hyper value=0;
    if(!node)return ERROR_INVALID_PARAMETER;
    *node=0;
    if(!available(c) || !child)return ERROR_INVALID_STATE;
    COMMON_RPC_ASYNC_WAIT(error,NULL,250,Client_ObserveNativeCreationAsync,REPORTER(c),child,flags,&value);
    if(!error)*node=(uint64_t)value;
    return error;
}
