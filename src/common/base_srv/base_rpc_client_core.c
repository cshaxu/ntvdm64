/* Smallest public-RPC replacement for the unavailable NT4 CSR port.  This
 * file owns no BaseSrv policy: it authenticates/binds one local process and
 * forwards only operations with an implemented copied endpoint. */
#include <windows.h>
#include <rpc.h>
#include <stdlib.h>
#include <stdio.h>
#include "service.h"
#include "common/base_srv/scope.h"
#include "common/base_srv/base_rpc_client.h"
#include "common/protocol/version.h" /* Shared metadata, no product behavior. */
#include "common/protocol/frontend_lifecycle.h"
#include "common/protocol/frontend_protocol.h"
#include "lib-win32/process-observation/console_members.h"
#include "lib-win32/rpc/local_binding.h"
#include "common/rpc/frontend_control.h"
#include "common/rpc/dos_observation.h"
#include "lib-win32/rpc/async_call.h"
#include "common/rpc/interface_query.h"
#include "common/base_srv/base_rpc_client_internal.h"

/* One authenticated connection per process. Role calls borrow this view. */
static struct {
    common_rpc_connection peer;
    HANDLE server,worker_shutdown,worker_console_close,worker_wow_task_close;
    PTP_WAIT watcher;
    void (*lost)(void *);
    void (*cleanup)(void);
    volatile LONG local_failure;
} client;

typedef struct wow_task_binding {
    struct wow_task_binding *next;
    uint64_t ticket;
    ULONG task;
    USHORT htask;
} wow_task_binding;

static SRWLOCK wow_tasks_lock = SRWLOCK_INIT;
static wow_task_binding *wow_tasks;

static void record_wow_task(wow_task_binding *entry)
{
    AcquireSRWLockExclusive(&wow_tasks_lock);
    entry->next = wow_tasks;
    wow_tasks = entry;
    ReleaseSRWLockExclusive(&wow_tasks_lock);
}

static void forget_wow_task(ULONG task, uint64_t ticket)
{
    wow_task_binding **link, *entry;
    AcquireSRWLockExclusive(&wow_tasks_lock);
    link = &wow_tasks;
    while ((entry = *link) != NULL) {
        if (ticket ? entry->ticket == ticket : (task == (ULONG)-1 || entry->task == task)) {
            *link = entry->next;
            HeapFree(GetProcessHeap(), 0, entry);
        } else {
            link = &entry->next;
        }
    }
    ReleaseSRWLockExclusive(&wow_tasks_lock);
}

void OpenNtBaseClientForgetWowTask(ULONG task)
{
    forget_wow_task(task, 0);
}

DWORD WINAPI OpenNtBaseClientFindWowTask(uint64_t identity, USHORT *htask)
{
    wow_task_binding *entry;
    if (!identity || !htask) return ERROR_INVALID_PARAMETER;
    *htask = 0;
    AcquireSRWLockShared(&wow_tasks_lock);
    for (entry = wow_tasks; entry; entry = entry->next) {
        if (entry->ticket == identity) {
            *htask = entry->htask;
            break;
        }
    }
    ReleaseSRWLockShared(&wow_tasks_lock);
    return *htask ? ERROR_SUCCESS : ERROR_NOT_FOUND;
}

/* Role facades borrow the one process binding; they never reconnect or set a
 * current role/instance. The app joins all callers before core disconnect. */
common_rpc_connection OpenNtBaseClientControlConnection(HANDLE *server)
{
    if(server)*server=client.server;
    return client.peer;
}

/* Registered during initialization before role threads borrow the connection. */
void OpenNtBaseClientOnDisconnect(void (*cleanup)(void))
{
    client.cleanup=cleanup;
}

DWORD OpenNtBaseClientObserveDosEvent(const common_dos_observation *fact,BOOL gap,HANDLE stop)
{
    return common_rpc_observe_dos_event(&client.peer,fact,gap,stop);
}

/* Notify only confirmed death of the authenticated service process. Neither
 * process termination nor role-specific resource cleanup belongs in transport. */
static void CALLBACK broker_lifetime_watch(PTP_CALLBACK_INSTANCE instance,void *context,
    PTP_WAIT wait,TP_WAIT_RESULT result)
{
    (void)wait;
    if (result != WAIT_OBJECT_0) return;
    CallbackMayRunLong(instance);
    (void)OpenNtBaseClientFailure(ERROR_INVALID_HANDLE);
    client.lost(context);
}

/* UNKNOWN_IF also occurs while a healthy-version endpoint drains. Query the
 * same authenticated local endpoint before calling it a version mismatch.
 * This never admits work or relaxes the subsequent Connect identity check. */
static DWORD classify_missing_interface(RPC_BINDING_HANDLE binding,ULONGLONG deadline)
{
    RPC_IF_ID expected;
    RPC_STATUS status=RpcIfInqId(Client_vdm_service_v70_0_c_ifspec,&expected);
    if (status) return status;
    return common_rpc_classify_interface(binding,&expected,deadline);
}

DWORD OpenNtBaseClientConnectCurrent(void)
{
    return OpenNtBaseClientConnectCurrentTimeout(INFINITE);
}

DWORD OpenNtBaseClientFailure(DWORD error)
{
    DWORD failure=(DWORD)InterlockedCompareExchange(&client.local_failure,0,0);
    if(failure)return failure;
    if(client.server && WaitForSingleObject(client.server,0)==WAIT_OBJECT_0)
        failure=ERROR_INVALID_HANDLE;
    if(failure){
        DWORD previous=(DWORD)InterlockedCompareExchange(&client.local_failure,(LONG)failure,0);
        return previous ? previous : failure;
    }
    return error;
}

DWORD OpenNtBaseClientConnectCurrentTimeout(DWORD milliseconds)
{
    static const unsigned char expected[APP_VERSION_BYTES]=APP_VERSION;
    unsigned char server_version[APP_VERSION_BYTES]={0};
    ULONG server_protocol=0;
    broker_rpc_scope scope;
    WCHAR endpoint[128];
    DWORD error=ERROR_GEN_FAILURE;
    ULONGLONG deadline=milliseconds==INFINITE ? 0 : GetTickCount64()+milliseconds;

    if(!milliseconds)return ERROR_TIMEOUT;
    if (client.peer.connection) return ERROR_ALREADY_EXISTS;
    if (!broker_rpc_capture_scope(&scope)) return GetLastError();
    wsprintfW(endpoint,BROKER_RPC_ENDPOINT_FORMAT,scope.session,
        (ULONG)scope.logon.HighPart,scope.logon.LowPart,scope.package_id);
    /* Preserve this source-shaped client's historical binding-failure result;
     * the neutral mechanism itself returns the precise RPC status. */
    if(common_rpc_bind_local(endpoint,&client.peer.binding))goto done;
    /* Original BaseSrvUpdateDOSEntry duplicates the authenticated worker's
     * self pseudo-handle; no broader process access is needed. */
    client.peer.process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE|PROCESS_DUP_HANDLE,
        FALSE,GetCurrentProcessId());
    if (!client.peer.process) { error=GetLastError(); goto done; }
    COMMON_RPC_ASYNC_WAIT(error,NULL,common_rpc_remaining_ms(deadline),Client_Connect,
        client.peer.binding,client.peer.process,APP_PROTOCOL_VERSION,
        (unsigned char *)expected,&server_protocol,server_version,&client.peer.connection,&client.peer.generation,
        &client.server,&client.worker_shutdown,&client.worker_console_close,&client.worker_wow_task_close);
    if (error==RPC_S_UNKNOWN_IF) error=classify_missing_interface(client.peer.binding,deadline);
    /* A confirmed legacy RPC major cannot decode this Connect signature. */
    if (error==RPC_S_PROCNUM_OUT_OF_RANGE ||
        (error==ERROR_REVISION_MISMATCH && !server_protocol)) {
        fprintf(stderr,"ntvdm client: version mismatch: local protocol=%u app=%s; broker RPC interface incompatible\n",
            APP_PROTOCOL_VERSION,APP_VERSION);
        error=ERROR_REVISION_MISMATCH;
    } else if (error==ERROR_REVISION_MISMATCH || (!error &&
        (server_protocol!=APP_PROTOCOL_VERSION || memcmp(server_version,expected,sizeof(expected))))) {
        fprintf(stderr,"ntvdm client: version mismatch: local protocol=%u app=%s; broker protocol=%lu app=%.32s\n",
            APP_PROTOCOL_VERSION,APP_VERSION,server_protocol,(const char *)server_version);
        error=ERROR_REVISION_MISMATCH;
    }
    if (!error && (!client.peer.connection || !client.peer.generation)) error=ERROR_INVALID_DATA;
    if (error) goto done;
    if (!client.server || WaitForSingleObject(client.server,0)!=WAIT_TIMEOUT) {
        error=RPC_S_SERVER_UNAVAILABLE; goto done;
    }
    error=ERROR_SUCCESS;
done:
    if (error) {
        error=OpenNtBaseClientFailure(error);
        /* A failed bootstrap has no admitted request to finalize. Context
         * rundown owns any partially accepted connection; do not spend a
         * second connect budget attempting a cleanup RPC. */
        client.local_failure=error;
        OpenNtBaseClientDisconnectCurrent();
    }
    return error;
}

DWORD OpenNtBaseClientReportCurrentConsoleMembers(void)
{
    DWORD count,error,*members=NULL;
    if (!common_rpc_connected(&client.peer)) return ERROR_INVALID_STATE;
    error=OpenNtBaseClientFailure(0);if(error)return error;
    /* Only the attached root samples identity. Preserve its two-read ceiling;
     * common owns allocation, never authentication or registration policy. */
    error=common_console_members_read(32,4096,2,&members,&count);
    if(error) {
        if(error==ERROR_BUFFER_OVERFLOW)error=ERROR_ARITHMETIC_OVERFLOW;
        if(error==ERROR_GEN_FAILURE)error=ERROR_INVALID_HANDLE;
        goto done;
    }
    COMMON_RPC_ASYNC_WAIT(error,client.server,INFINITE,Client_ReportConsoleMembers,
        COMMON_RPC_PEER(&client.peer),count,members);
    error=OpenNtBaseClientFailure(error);
done:
    common_console_members_release(members);
    return error;
}

DWORD OpenNtBaseClientWatchBroker(void (*lost)(void *),void *context)
{
    if (!client.server || !lost) return ERROR_INVALID_STATE;
    if (client.watcher) return ERROR_ALREADY_EXISTS;
    client.watcher=CreateThreadpoolWait(broker_lifetime_watch,context,NULL);
    if(!client.watcher)return GetLastError();
    client.lost=lost;
    SetThreadpoolWait(client.watcher,client.server,NULL);
    return ERROR_SUCCESS;
}

void OpenNtBaseClientStopBrokerWatch(void)
{
    if(!client.watcher)return;
    SetThreadpoolWait(client.watcher,NULL,NULL);
    WaitForThreadpoolWaitCallbacks(client.watcher,TRUE);
    CloseThreadpoolWait(client.watcher);
    client.watcher=NULL;
}

void OpenNtBaseClientDisconnectCurrent(void)
{
    OpenNtBaseClientStopBrokerWatch();
    if (!client.local_failure && common_rpc_connected(&client.peer) &&
        (!client.server || WaitForSingleObject(client.server,0)==WAIT_TIMEOUT)) {
        DWORD ignored;
        COMMON_RPC_ASYNC_WAIT(ignored,client.server,INFINITE,Client_Disconnect,
            client.peer.binding,client.peer.process,client.peer.generation,&client.peer.connection);
    }
    common_rpc_discard(&client.peer.process);
    common_rpc_discard(&client.server);
    common_rpc_discard(&client.worker_shutdown);
    common_rpc_discard(&client.worker_console_close);
    common_rpc_discard(&client.worker_wow_task_close);
    if (client.peer.binding) RpcBindingFree(&client.peer.binding);
    if (client.cleanup) client.cleanup();
    OpenNtBaseClientForgetWowTask((ULONG)-1);
    ZeroMemory(&client,sizeof(client));
}

DWORD OpenNtBaseClientCompleteWorkerChannel(DWORD request,DWORD exit_code)
{
    return OpenNtBaseClientCompleteNativeRequest(request,exit_code,0,0);
}
DWORD OpenNtBaseClientBindNativeTarget(DWORD request,HANDLE target,HANDLE receipt)
{
    DWORD error=ERROR_INVALID_STATE;
    if(!request || !target || !receipt || !common_rpc_connected(&client.peer))
        return error;
    error=OpenNtBaseClientFailure(0);if(error)return error;
    COMMON_RPC_ASYNC(error,Client_BindNativeTarget,COMMON_RPC_PEER(&client.peer),request,target,receipt);
    return OpenNtBaseClientFailure(error);
}

DWORD OpenNtBaseClientBrokerProcess(HANDLE *server)
{
    if(!server)return ERROR_INVALID_PARAMETER;
    *server=NULL;
    if(OpenNtBaseClientFailure(0))return client.local_failure;
    if(!client.server)return ERROR_INVALID_STATE;
    return DuplicateHandle(GetCurrentProcess(),client.server,GetCurrentProcess(),
        server,PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,0) ? 0 : GetLastError();
}
DWORD OpenNtBaseClientStartNativeWorker(DWORD native_type,HANDLE *worker)
{
    DWORD error=ERROR_INVALID_STATE;
    if(!worker)return ERROR_INVALID_PARAMETER;
    *worker=NULL;
    BASE_CALL(error,client.peer,Client_StartNativeWorker,native_type,worker);
    if(error)common_rpc_discard(worker);
    return error;
}
DWORD OpenNtBaseClientStartFrontend(uint64_t window,BOOL borrowed,
    HANDLE *root,HANDLE *capability,HANDLE *restored)
{
    DWORD error;
    if(!root || !capability || !restored)return ERROR_INVALID_PARAMETER;
    *root=*capability=*restored=NULL;
    error=OpenNtBaseClientFailure(0);if(error)return error;
    error=OpenNtBaseClientFailure(common_rpc_start_frontend(&client.peer,window,borrowed,root,capability,restored));
    /* A successful wire reply can race confirmed service loss. Do not leak
     * its attachments or publish success after the final failure decision. */
    if(error){
        if(*root)CloseHandle(*root);if(*capability)CloseHandle(*capability);
        if(*restored)CloseHandle(*restored);
        *root=*capability=*restored=NULL;
    }
    return error;
}

DWORD OpenNtBaseClientWaitFrontendConsoleRestored(void)
{
    DWORD error=OpenNtBaseClientFailure(0);
    if(error)return error;
    return OpenNtBaseClientFailure(common_rpc_wait_frontend_console_restored(&client.peer));
}

DWORD OpenNtBaseClientWorkerShutdownEvent(HANDLE *shutdown)
{
    if(!shutdown)return ERROR_INVALID_PARAMETER;
    *shutdown=NULL;
    if(!client.worker_shutdown)return ERROR_ACCESS_DENIED;
    return DuplicateHandle(GetCurrentProcess(),client.worker_shutdown,GetCurrentProcess(),
        shutdown,SYNCHRONIZE,FALSE,0) ? ERROR_SUCCESS : GetLastError();
}

DWORD OpenNtBaseClientWorkerControls(HANDLE *server,HANDLE *shutdown,HANDLE *console_close,HANDLE *wow_task_close)
{
    if(!server || !shutdown || !console_close || !wow_task_close)return ERROR_INVALID_PARAMETER;
    *server=NULL;*shutdown=NULL;*console_close=NULL;*wow_task_close=NULL;
    if(!client.peer.connection || !client.server || !client.worker_shutdown)return ERROR_INVALID_STATE;
    *server=client.server;*shutdown=client.worker_shutdown;*console_close=client.worker_console_close;
    *wow_task_close=client.worker_wow_task_close;
    return ERROR_SUCCESS;
}

DWORD WINAPI OpenNtBaseClientBindWowTask(ULONG task,USHORT htask,uint64_t *identity)
{
    DWORD error;hyper value=0;
    wow_task_binding *entry;
    /* Shared WOW supplies its original iTask; a separate WOW is authenticated
     * by its consumed one-shot reservation and deliberately supplies zero. */
    if(!identity || !htask)return ERROR_INVALID_PARAMETER;*identity=0;
    if(!common_rpc_connected(&client.peer))return ERROR_ACCESS_DENIED;
    entry = HeapAlloc(GetProcessHeap(), 0, sizeof(*entry));
    if (!entry) return ERROR_NOT_ENOUGH_MEMORY;
    COMMON_RPC_ASYNC_WAIT(error,client.server,INFINITE,Client_BindWowTask,
        COMMON_RPC_PEER(&client.peer),task,htask,&value);
    error=OpenNtBaseClientFailure(error);
    if (error || !value) {
        HeapFree(GetProcessHeap(), 0, entry);
        return error ? error : ERROR_INVALID_DATA;
    }
    entry->ticket = (uint64_t)value;
    entry->task = task;
    entry->htask = htask;
    record_wow_task(entry);
    *identity = (uint64_t)value;
    return ERROR_SUCCESS;
}
DWORD WINAPI OpenNtBaseClientRetireWowTask(uint64_t identity)
{
    DWORD error;
    if(!identity)return ERROR_INVALID_PARAMETER;
    forget_wow_task(0, identity);
    if(!common_rpc_connected(&client.peer))return ERROR_ACCESS_DENIED;
    COMMON_RPC_ASYNC_WAIT(error,client.server,INFINITE,Client_RetireWowTask,
        COMMON_RPC_PEER(&client.peer),(hyper)identity);
    return OpenNtBaseClientFailure(error);
}
DWORD OpenNtBaseClientTakeWowTaskClose(uint64_t *identity)
{
    DWORD error;hyper value=0;
    if(!identity)return ERROR_INVALID_PARAMETER;*identity=0;
    if(!common_rpc_connected(&client.peer))return ERROR_ACCESS_DENIED;
    COMMON_RPC_ASYNC_WAIT(error,client.server,INFINITE,Client_TakeWowTaskClose,
        COMMON_RPC_PEER(&client.peer),&value);
    if(!error)*identity=(uint64_t)value;
    return OpenNtBaseClientFailure(error);
}
DWORD WINAPI OpenNtBaseClientFailWowTaskClose(uint64_t identity)
{
    DWORD error;
    if(!identity)return ERROR_INVALID_PARAMETER;
    if(!common_rpc_connected(&client.peer))return ERROR_ACCESS_DENIED;
    COMMON_RPC_ASYNC_WAIT(error,client.server,INFINITE,Client_FailWowTaskClose,
        COMMON_RPC_PEER(&client.peer),(hyper)identity);
    return OpenNtBaseClientFailure(error);
}

static DWORD client_request_exit(DWORD scope)
{
    DWORD error=OpenNtBaseClientFailure(0);
    if(error)return error;
    if(!common_rpc_connected(&client.peer))return ERROR_INVALID_STATE;
    /* Local RPC ignores RPC_C_OPT_CALL_TIMEOUT. Reuse the existing async
     * completion/cancellation owner without changing concurrent GetNext calls. */
    COMMON_RPC_ASYNC_WAIT(error,client.server,INFINITE,Client_RequestParticipantExit,
        COMMON_RPC_PEER(&client.peer),scope);
    return OpenNtBaseClientFailure(error);
}

DWORD OpenNtBaseClientRequestParticipantExit(void)
{ return client_request_exit(OPENNT_EXIT_PARTICIPANT); }

DWORD OpenNtBaseClientRequestConsoleExit(void)
{ return client_request_exit(OPENNT_EXIT_CONSOLE); }

DWORD OpenNtBaseClientRetainFrontendRoot(HANDLE capability,HANDLE *root,DWORD *generation)
{
    DWORD error=ERROR_INVALID_STATE;
    if (!root || !generation) return ERROR_INVALID_PARAMETER;
    *root=NULL;*generation=0;
    if (!common_rpc_connected(&client.peer)) return error;
    error=OpenNtBaseClientFailure(0);if(error)return error;
    COMMON_RPC_ASYNC(error,Client_RetainFrontendRoot,COMMON_RPC_PEER(&client.peer),
        capability,root,generation);
    error=OpenNtBaseClientFailure(error);
    if (error) {
        common_rpc_discard(root);
        *generation=0;
    }
    return error;
}

DWORD OpenNtBaseClientRequestFrontend(HANDLE capability)
{
    DWORD error=ERROR_INVALID_STATE;
    if (!common_rpc_connected(&client.peer)) return error;
    error=OpenNtBaseClientFailure(0);if(error)return error;
    COMMON_RPC_ASYNC(error,Client_RequestFrontend,COMMON_RPC_PEER(&client.peer),capability);
    return OpenNtBaseClientFailure(error);
}
