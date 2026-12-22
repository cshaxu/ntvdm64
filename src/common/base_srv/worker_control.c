#include "base_rpc_client_internal.h"
#include "common/protocol/frontend_protocol.h"

/* A WOW worker can have no frontend. A registered native receiver must
 * always get its release handle before starting input or presentation. */
#define RETURN_EVENT(output,required,stub,...) do { \
    DWORD status; \
    if (!output) return ERROR_INVALID_PARAMETER; \
    *output=NULL; \
    BASE_CALL(status,stub,__VA_ARGS__); \
    if (status) common_rpc_discard(output); \
    return (required) && !status && !*output ? ERROR_INVALID_HANDLE : status; \
} while (0)

DWORD OpenNtBaseClientWorkerFrontendCapability(HANDLE *event)
{
    RETURN_EVENT(event,FALSE,Client_WorkerFrontendCapability,event);
}
DWORD OpenNtBaseClientAcquireConsoleContext(HANDLE frontend,HANDLE *event)
{
    RETURN_EVENT(event,FALSE,Client_AcquireConsoleContext,frontend,event);
}
DWORD OpenNtBaseClientOpenNativeBackend(HANDLE *release)
{
    RETURN_EVENT(release,TRUE,Client_OpenNativeBackend,release);
}
DWORD OpenNtBaseClientBindConsoleContext(HANDLE context)
{
    BASE_RETURN(Client_BindConsoleContext,context);
}
DWORD OpenNtBaseClientRegisterNativeBackend(HANDLE frontend)
{
    BASE_RETURN(Client_RegisterNativeBackend,frontend);
}
DWORD OpenNtBaseClientWorkerIoTransition(DWORD action)
{
    BASE_RETURN(Client_WorkerIoTransition,action);
}
DWORD OpenNtBaseClientWorkerIoCheckpoint(DWORD reason,DWORD request,DWORD *decision)
{
    DWORD status;
    if (!decision) return ERROR_INVALID_PARAMETER;
    *decision=WORKER_IO_KEEP;
    BASE_CALL(status,Client_WorkerIoCheckpoint,reason,request,decision);
    if (!status && *decision!=WORKER_IO_KEEP && *decision!=WORKER_IO_RELEASE)
        status=ERROR_INVALID_DATA;
    if (status) *decision=WORKER_IO_KEEP;
    return status;
}
DWORD OpenNtBaseClientWaitFrontend(HANDLE *pipe,HANDLE *frontend,DWORD *generation,HANDLE *ready)
{
    DWORD status;
    if (!pipe || !frontend || !generation || !ready) return ERROR_INVALID_PARAMETER;
    *pipe=*frontend=*ready=NULL;
    BASE_CALL(status,Client_WaitFrontend,pipe,frontend,generation,ready);
    if (status) {
        common_rpc_discard(pipe);
        common_rpc_discard(frontend);
        common_rpc_discard(ready);
        *generation=0;
    }
    return status;
}
