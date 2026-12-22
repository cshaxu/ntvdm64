#pragma once
#include <windows.h>
#include <stdint.h>
#include <rpc.h>
#include "service.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Borrowed per call. Successful array results require MIDL_user_free. */
typedef struct common_rpc_management {
    RPC_BINDING_HANDLE binding;
    HANDLE process;
} common_rpc_management;
DWORD common_rpc_task_snapshot(const common_rpc_management *,ULONG *count,DTASKMGR_WORKER **items);
DWORD common_rpc_close_management_node(const common_rpc_management *,const DTASKMGR_KEY *);
DWORD common_rpc_worker_task_trace(const common_rpc_management *,const DTASKMGR_KEY *,
    ULONG *coverage,ULONG *count,WORKER_TRACE_NODE **items);
DWORD common_rpc_observe_native_creation_bounded(const common_rpc_management *,HANDLE child,
    DWORD flags,uint64_t *node);
#ifdef __cplusplus
}
#endif
