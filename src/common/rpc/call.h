#pragma once
#include "lib-win32/rpc/async_call.h"

/* Keep generated stub prototypes visible to the compiler. Only the stub
 * invocation may fault here. Always drain a successfully initialized call. */
#define COMMON_RPC_TRY(status,operation) do { \
    RpcTryExcept { operation; } \
    RpcExcept(1) { (status)=RpcExceptionCode(); } \
    RpcEndExcept \
} while (0)

#define COMMON_RPC_ASYNC_WAIT(status,stop,timeout,stub,...) do { \
    RPC_ASYNC_STATE pending_rpc; \
    (status)=common_rpc_begin_async(&pending_rpc); \
    if (!(status)) { \
        COMMON_RPC_TRY(status,stub(&pending_rpc,__VA_ARGS__)); \
        (status)=common_rpc_end_async(&pending_rpc,status,stop,timeout); \
    } \
} while (0)
#define COMMON_RPC_ASYNC(status,stub,...) \
    COMMON_RPC_ASYNC_WAIT(status,NULL,INFINITE,stub,__VA_ARGS__)
