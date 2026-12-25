#pragma once
#include "base_rpc_client.h"
#include "common/rpc/connection.h"
#include "common/rpc/call.h"
common_rpc_connection OpenNtBaseClientControlConnection(HANDLE *server);
void OpenNtBaseClientOnDisconnect(void (*clean)(void));
void OpenNtBaseClientForgetWowTask(ULONG task);

static __inline DWORD base_release(DWORD error,HANDLE *a,HANDLE *b,HANDLE *c)
{
    if(error) {
        lib_win32_handle_discard(a);
        lib_win32_handle_discard(b);
        lib_win32_handle_discard(c);
    }
    return error;
}
#define BASE_TRANSACTION(result,transport,watch,valid,method,...) do { \
    (result)=ERROR_INVALID_STATE; \
    HANDLE base_stop=NULL; \
    common_rpc_connection base_view=OpenNtBaseClientControlConnection((watch) ? &base_stop : NULL); \
    (transport)=common_rpc_connected(&base_view) ? OpenNtBaseClientFailure(0) : \
        (watch) ? ERROR_INVALID_STATE : OpenNtBaseClientFailure(ERROR_INVALID_STATE); \
    if(!(transport) && !(valid))(transport)=ERROR_INVALID_PARAMETER; \
    if(!(transport)) { \
        RPC_EXCHANGE(transport,&(result),base_stop,INFINITE,method,COMMON_RPC_PEER(&base_view),__VA_ARGS__); \
        (transport)=OpenNtBaseClientFailure(transport); \
    } \
    if(transport)(result)=(transport); \
} while(0)
#define BASE_INVOKE(result,watch,valid,stub,...) do { \
    DWORD base_error; \
    BASE_TRANSACTION(result,base_error,watch,valid,stub,__VA_ARGS__); \
} while(0)
#define BASE_CALL(result,stub,...) BASE_INVOKE(result,FALSE,TRUE,stub,__VA_ARGS__)
#define BASE_WAIT(result,stub,...) BASE_INVOKE(result,TRUE,TRUE,stub,__VA_ARGS__)
#define BASE_FINISH(result,transport,stub,...) BASE_TRANSACTION(result,transport,FALSE,TRUE,stub,__VA_ARGS__)
#define BASE_RETURN(stub,...) do { DWORD code_; BASE_CALL(code_,stub,__VA_ARGS__); return code_; } while(0)
