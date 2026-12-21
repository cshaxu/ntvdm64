/* Project-added worker/control RPC adaptation; not original VDM dispatch,
 * task completion, blocking/resume or resource lifetime decisions. */
#include "base_rpc_client_internal.h"
#include "common/protocol/frontend_lifecycle.h"
#include "common/protocol/frontend_protocol.h"

typedef error_status_t (*worker_event_rpc)(PRPC_ASYNC_STATE,handle_t,VDM_CONNECTION,HANDLE,ULONG,HANDLE *);
static DWORD worker_event(HANDLE *output,
    worker_event_rpc invoke,BOOL required)
{
    common_rpc_connection state=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    HANDLE local=NULL;
    if (!output) return ERROR_INVALID_PARAMETER;
    *output=NULL;
    BASE_CALL(error,state,invoke,&local);
    if(error){if(local)CloseHandle(local);return error;}
    if(required && !local)return ERROR_INVALID_HANDLE;
    *output=local;return ERROR_SUCCESS;
}
DWORD OpenNtBaseClientWorkerFrontendCapability(HANDLE *capability)
{ return worker_event(capability,Client_WorkerFrontendCapability,FALSE); }

DWORD OpenNtBaseClientAcquireConsoleContext(HANDLE frontend,HANDLE *capability)
{
    common_rpc_connection state=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    if (!capability) return ERROR_INVALID_PARAMETER;
    *capability=NULL;
    BASE_CALL(error,state,Client_AcquireConsoleContext,frontend,capability);
    if(error)common_rpc_discard(capability);
    return error;
}

typedef error_status_t (*worker_handle_rpc)(PRPC_ASYNC_STATE,handle_t,VDM_CONNECTION,HANDLE,ULONG,HANDLE);
static DWORD worker_handle(HANDLE handle,worker_handle_rpc invoke)
{
    common_rpc_connection state=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    BASE_CALL(error,state,invoke,handle);
    return error;
}
DWORD OpenNtBaseClientBindConsoleContext(HANDLE capability)
{ return worker_handle(capability,Client_BindConsoleContext); }
DWORD OpenNtBaseClientRegisterNativeBackend(HANDLE frontend)
{ return worker_handle(frontend,Client_RegisterNativeBackend); }

DWORD OpenNtBaseClientWorkerIoCheckpoint(DWORD reason,DWORD request,DWORD *decision)
{
    common_rpc_connection state=OpenNtBaseClientControlConnection(NULL);
    DWORD error,local=WORKER_IO_KEEP;
    if(!decision)return ERROR_INVALID_PARAMETER;
    *decision=WORKER_IO_KEEP;
    BASE_CALL(error,state,Client_WorkerIoCheckpoint,reason,request,&local);
    if(error)return error;
    if(local!=WORKER_IO_KEEP && local!=WORKER_IO_RELEASE)return ERROR_INVALID_DATA;
    *decision=local;return ERROR_SUCCESS;
}
DWORD OpenNtBaseClientWorkerIoTransition(DWORD action)
{
    common_rpc_connection state=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    BASE_CALL(error,state,Client_WorkerIoTransition,action);
    return error;
}

DWORD OpenNtBaseClientWorkerIoReleaseEvent(HANDLE *release)
{ return worker_event(release,Client_WorkerIoReleaseEvent,TRUE); }

DWORD OpenNtBaseClientWaitFrontend(HANDLE *pipe,HANDLE *frontend,DWORD *frontend_generation,HANDLE *ready)
{
    common_rpc_connection state=OpenNtBaseClientControlConnection(NULL);
    DWORD error;
    if (!pipe || !frontend || !frontend_generation || !ready) return ERROR_INVALID_PARAMETER;
    *pipe=NULL; *frontend=NULL; *frontend_generation=0;*ready=NULL;
    BASE_CALL(error,state,Client_WaitFrontend,
        pipe,frontend,frontend_generation,ready);
    if (error) {
        common_rpc_discard(pipe);
        common_rpc_discard(frontend);
        common_rpc_discard(ready);
        *frontend_generation=0;
    }
    return error;
}
