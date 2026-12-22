#pragma once
#include <windows.h>
#include <rpc.h>
#include <stdint.h>
#include "service.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct common_rpc_management {
    RPC_BINDING_HANDLE binding;
    HANDLE process;
} common_rpc_management;
DWORD common_rpc_task_snapshot(const common_rpc_management *,ULONG *,DTASKMGR_WORKER **);
DWORD common_rpc_close_management_node(const common_rpc_management *,const DTASKMGR_KEY *);
DWORD common_rpc_worker_task_trace(const common_rpc_management *,const DTASKMGR_KEY *,ULONG *,ULONG *,WORKER_TRACE_NODE **);
DWORD common_rpc_observe_native_creation_bounded(const common_rpc_management *,HANDLE,DWORD,uint64_t *);
#ifdef __cplusplus
}
#endif
