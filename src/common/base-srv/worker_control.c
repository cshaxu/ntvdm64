#include "base_rpc_client_internal.h"
#include "common/protocol/frontend_protocol_interface.h"

DWORD common_base_srv_client_join_frontend(HANDLE frontend,HANDLE execution,HANDLE *root,DWORD *generation)
{
    DWORD error;
    if(!root || !generation)return ERROR_INVALID_PARAMETER;
    *root=NULL;
    COMMON_BASE_SRV_CALL(error,Client_JoinFrontend,frontend,execution,root,generation);
    if(!error && (!*root || !*generation))error=ERROR_INVALID_DATA;
    if(error)*generation=0;
    return common_base_srv_release(error,root,NULL,NULL);
}

DWORD common_base_srv_client_wait_frontend(HANDLE *pipe,HANDLE *frontend,DWORD *generation,HANDLE *ready)
{
    DWORD error;
    if(!pipe || !frontend || !generation || !ready)return ERROR_INVALID_PARAMETER;
    *pipe=*frontend=*ready=NULL;
    COMMON_BASE_SRV_WAIT(error,Client_WaitFrontend,pipe,frontend,generation,ready);
    if(!error && (!*pipe || !*frontend || !*generation || !*ready))error=ERROR_INVALID_DATA;
    if(error)*generation=0;
    return common_base_srv_release(error,pipe,frontend,ready);
}

DWORD common_base_srv_client_worker_io_checkpoint(DWORD reason,DWORD request,DWORD *decision)
{
    DWORD error;
    if(!decision)return ERROR_INVALID_PARAMETER;
    COMMON_BASE_SRV_CALL(error,Client_WorkerIoCheckpoint,reason,request,decision);
    if(!error && *decision>COMMON_PROTOCOL_WORKER_IO_RELEASE)error=ERROR_INVALID_DATA;
    if(error)*decision=COMMON_PROTOCOL_WORKER_IO_KEEP;
    return error;
}

DWORD common_base_srv_client_worker_io_transition(DWORD action)
{ COMMON_BASE_SRV_RETURN(Client_WorkerIoTransition,action); }

DWORD common_base_srv_client_register_native_backend(HANDLE frontend)
{ COMMON_BASE_SRV_RETURN(Client_RegisterNativeBackend,frontend); }

#define COMMON_BASE_SRV_RECEIVE_EVENT(required,stub,...) do { \
    DWORD error; \
    if(!event)return ERROR_INVALID_PARAMETER; \
    *event=NULL; \
    COMMON_BASE_SRV_CALL(error,stub,__VA_ARGS__); \
    return common_base_srv_release((required) && !error && !*event ? ERROR_INVALID_HANDLE : error,event,NULL,NULL); \
} while(0)

DWORD common_base_srv_client_acquire_console_context(HANDLE frontend,HANDLE *event)
{ COMMON_BASE_SRV_RECEIVE_EVENT(FALSE,Client_AcquireConsoleContext,frontend,event); }
DWORD common_base_srv_client_worker_frontend_capability(HANDLE *event)
{ COMMON_BASE_SRV_RECEIVE_EVENT(FALSE,Client_WorkerFrontendCapability,event); }
DWORD common_base_srv_client_open_native_backend(HANDLE *event)
{ COMMON_BASE_SRV_RECEIVE_EVENT(TRUE,Client_OpenNativeBackend,event); }
