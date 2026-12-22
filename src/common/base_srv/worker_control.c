#include "base_rpc_client_internal.h"
#include "common/protocol/frontend_protocol.h"

DWORD OpenNtBaseClientJoinFrontend(HANDLE frontend,HANDLE execution,HANDLE *root,DWORD *generation)
{
    DWORD error;
    if(!root || !generation)return ERROR_INVALID_PARAMETER;
    *root=NULL;
    BASE_CALL(error,Client_JoinFrontend,frontend,execution,root,generation);
    if(!error && (!*root || !*generation))error=ERROR_INVALID_DATA;
    if(error)*generation=0;
    return base_release(error,root,NULL,NULL);
}

DWORD OpenNtBaseClientWaitFrontend(HANDLE *pipe,HANDLE *frontend,DWORD *generation,HANDLE *ready)
{
    DWORD error;
    if(!pipe || !frontend || !generation || !ready)return ERROR_INVALID_PARAMETER;
    *pipe=*frontend=*ready=NULL;
    BASE_WAIT(error,Client_WaitFrontend,pipe,frontend,generation,ready);
    if(!error && (!*pipe || !*frontend || !*generation || !*ready))error=ERROR_INVALID_DATA;
    if(error)*generation=0;
    return base_release(error,pipe,frontend,ready);
}

DWORD OpenNtBaseClientWorkerIoCheckpoint(DWORD reason,DWORD request,DWORD *decision)
{
    DWORD error;
    if(!decision)return ERROR_INVALID_PARAMETER;
    BASE_CALL(error,Client_WorkerIoCheckpoint,reason,request,decision);
    if(!error && *decision>WORKER_IO_RELEASE)error=ERROR_INVALID_DATA;
    if(error)*decision=WORKER_IO_KEEP;
    return error;
}

DWORD OpenNtBaseClientWorkerIoTransition(DWORD action)
{ BASE_RETURN(Client_WorkerIoTransition,action); }

DWORD OpenNtBaseClientRegisterNativeBackend(HANDLE frontend)
{ BASE_RETURN(Client_RegisterNativeBackend,frontend); }

#define RECEIVE_EVENT(required,stub,...) do { \
    DWORD error; \
    if(!event)return ERROR_INVALID_PARAMETER; \
    *event=NULL; \
    BASE_CALL(error,stub,__VA_ARGS__); \
    return base_release((required) && !error && !*event ? ERROR_INVALID_HANDLE : error,event,NULL,NULL); \
} while(0)

DWORD OpenNtBaseClientAcquireConsoleContext(HANDLE frontend,HANDLE *event)
{ RECEIVE_EVENT(FALSE,Client_AcquireConsoleContext,frontend,event); }
DWORD OpenNtBaseClientWorkerFrontendCapability(HANDLE *event)
{ RECEIVE_EVENT(FALSE,Client_WorkerFrontendCapability,event); }
DWORD OpenNtBaseClientOpenNativeBackend(HANDLE *event)
{ RECEIVE_EVENT(TRUE,Client_OpenNativeBackend,event); }
