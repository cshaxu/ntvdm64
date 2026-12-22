#pragma once
#include "lib-win32/rpc/async_call.h"

/* RPC exceptions apply to dispatch only. The caller still owns the event. */
#define COMMON_RPC_TRY(status,operation) do { \
    RpcTryExcept { operation; } \
    RpcExcept(1) { (status)=RpcExceptionCode(); } RpcEndExcept \
} while(0)
#define COMMON_RPC_ASYNC_WAIT(status,stop,timeout,stub,...) do { \
    RPC_ASYNC_STATE pending_; \
    (status)=common_rpc_begin_async(&pending_); \
    if(!(status)) { \
        COMMON_RPC_TRY(status,stub(&pending_,__VA_ARGS__)); \
        (status)=common_rpc_end_async(&pending_,status,stop,timeout); \
    } \
} while(0)
#define COMMON_RPC_ASYNC(status,stub,...) COMMON_RPC_ASYNC_WAIT(status,NULL,INFINITE,stub,__VA_ARGS__)
