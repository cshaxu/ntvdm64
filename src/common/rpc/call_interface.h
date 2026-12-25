#pragma once
#include "lib-win32/rpc/async_call_interface.h"

#define COMMON_RPC_TRY(error,call) do { \
    RpcTryExcept { call; } RpcExcept(1) { (error)=RpcExceptionCode(); } RpcEndExcept \
} while(0)

/* Keep the transport result separate for operations carrying a failure receipt. */
#define COMMON_RPC_EXCHANGE(error,reply,stop,ms,method,...) do { \
    RPC_ASYNC_STATE rpc_state; \
    (error)=lib_win32_rpc_begin_async(&rpc_state); \
    if(!(error)) { \
        COMMON_RPC_TRY(error,method(&rpc_state,__VA_ARGS__)); \
        (error)=lib_win32_rpc_finish_async(&rpc_state,error,stop,ms,reply); \
    } \
} while(0)
#define COMMON_RPC_ASYNC_WAIT(error,stop,ms,stub,...) do { \
    DWORD rpc_reply=ERROR_INVALID_STATE; \
    COMMON_RPC_EXCHANGE(error,&rpc_reply,stop,ms,stub,__VA_ARGS__); \
    if(!(error))(error)=rpc_reply; \
} while(0)
#define COMMON_RPC_ASYNC(error,stub,...) COMMON_RPC_ASYNC_WAIT(error,NULL,INFINITE,stub,__VA_ARGS__)
