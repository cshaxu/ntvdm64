#pragma once
#include "base_rpc_client_interface.h"
#include "common/rpc/connection_interface.h"
#include "common/rpc/call_interface.h"
common_rpc_connection common_base_srv_client_control_connection(HANDLE *server);
void common_base_srv_client_on_disconnect(void (*clean)(void));
void common_base_srv_client_forget_wow_task(ULONG task);

static __inline DWORD common_base_srv_release(DWORD error,HANDLE *a,HANDLE *b,HANDLE *c)
{
    if(error) {
        lib_win32_handle_discard(a);
        lib_win32_handle_discard(b);
        lib_win32_handle_discard(c);
    }
    return error;
}
#define COMMON_BASE_SRV_TRANSACTION(result,transport,watch,valid,method,...) do { \
    (result)=ERROR_INVALID_STATE; \
    HANDLE base_stop=NULL; \
    common_rpc_connection base_view=common_base_srv_client_control_connection((watch) ? &base_stop : NULL); \
    (transport)=common_rpc_connected(&base_view) ? common_base_srv_client_failure(0) : \
        (watch) ? ERROR_INVALID_STATE : common_base_srv_client_failure(ERROR_INVALID_STATE); \
    if(!(transport) && !(valid))(transport)=ERROR_INVALID_PARAMETER; \
    if(!(transport)) { \
        COMMON_RPC_EXCHANGE(transport,&(result),base_stop,INFINITE,method,COMMON_RPC_PEER(&base_view),__VA_ARGS__); \
        (transport)=common_base_srv_client_failure(transport); \
    } \
    if(transport)(result)=(transport); \
} while(0)
#define COMMON_BASE_SRV_INVOKE(result,watch,valid,stub,...) do { \
    DWORD base_error; \
    COMMON_BASE_SRV_TRANSACTION(result,base_error,watch,valid,stub,__VA_ARGS__); \
} while(0)
#define COMMON_BASE_SRV_CALL(result,stub,...) COMMON_BASE_SRV_INVOKE(result,FALSE,TRUE,stub,__VA_ARGS__)
#define COMMON_BASE_SRV_WAIT(result,stub,...) COMMON_BASE_SRV_INVOKE(result,TRUE,TRUE,stub,__VA_ARGS__)
#define COMMON_BASE_SRV_FINISH(result,transport,stub,...) COMMON_BASE_SRV_TRANSACTION(result,transport,FALSE,TRUE,stub,__VA_ARGS__)
#define COMMON_BASE_SRV_RETURN(stub,...) do { DWORD code_; COMMON_BASE_SRV_CALL(code_,stub,__VA_ARGS__); return code_; } while(0)
