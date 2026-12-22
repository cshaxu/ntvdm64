#pragma once
#include "base_rpc_client.h"
#include "common/rpc/connection.h"
#include "common/rpc/call.h"

void OpenNtBaseClientOnDisconnect(void (*cleanup)(void));
common_rpc_connection OpenNtBaseClientControlConnection(HANDLE *server);
void OpenNtBaseClientForgetWowTask(ULONG task);

/* Ordinary requests observe loss at the call boundaries. Server-bound
 * requests also wait on the process, and reject an absent peer first. */
#define BASE_INVOKE(status,watch,valid,stub,...) do { \
    HANDLE broker_stop=NULL; \
    common_rpc_connection view_=OpenNtBaseClientControlConnection((watch) ? &broker_stop : NULL); \
    BOOL online_=common_rpc_connected(&view_); \
    (status)=((watch) && !online_) ? ERROR_INVALID_STATE : OpenNtBaseClientFailure(0); \
    if(!(status) && !online_) (status)=ERROR_INVALID_STATE; \
    if(!(status) && !(valid)) (status)=ERROR_INVALID_PARAMETER; \
    if(!(status)) { \
        COMMON_RPC_ASYNC_WAIT(status,broker_stop,INFINITE,stub,COMMON_RPC_PEER(&view_),__VA_ARGS__); \
        (status)=OpenNtBaseClientFailure(status); \
    } \
} while(0)
#define BASE_WAIT(status,stub,...) BASE_INVOKE(status,TRUE,TRUE,stub,__VA_ARGS__)
#define BASE_CALL(status,stub,...) BASE_INVOKE(status,FALSE,TRUE,stub,__VA_ARGS__)
#define BASE_RETURN(stub,...) do { DWORD result_; BASE_CALL(result_,stub,__VA_ARGS__); return result_; } while(0)
