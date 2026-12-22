#include "base_rpc_client_internal.h"
#include "scope.h"
#include "common/protocol/frontend_lifecycle.h"
#include "common/protocol/version.h"
#include "common/rpc/interface_query.h"
#include "lib-win32/process-observation/console_members.h"
#include "lib-win32/rpc/local_binding.h"
#include <stdio.h>
#include <string.h>

/* Connect publishes a single borrowed process view. The owner joins all
 * role callers before disconnect. A failed admission never sends Disconnect. */
enum { BASE_SERVER, BASE_SHUTDOWN, BASE_CONSOLE_CLOSE, BASE_TASK_CLOSE, BASE_CONTROL_COUNT };
static common_rpc_connection peer;
static HANDLE control[BASE_CONTROL_COUNT];
static PTP_WAIT watcher;
static void (*on_loss)(void *);
static void (*on_release)(void);
static unsigned char application[APP_VERSION_BYTES]=APP_VERSION;

common_rpc_connection OpenNtBaseClientControlConnection(HANDLE *server)
{
    if(server)*server=control[BASE_SERVER];
    return peer;
}

void OpenNtBaseClientOnDisconnect(void (*cleanup)(void))
{ on_release=cleanup; }

DWORD OpenNtBaseClientFailure(DWORD error)
{
    return control[BASE_SERVER] && WaitForSingleObject(control[BASE_SERVER],0)==WAIT_OBJECT_0
        ? ERROR_INVALID_HANDLE : error;
}

static void release_binding(void)
{
    common_rpc_discard(&peer.process);
    for(unsigned i=0;i<BASE_CONTROL_COUNT;i++)common_rpc_discard(&control[i]);
    if(peer.binding)RpcBindingFree(&peer.binding);
    if(on_release)on_release();
    on_release=NULL;
    OpenNtBaseClientForgetWowTask((ULONG)-1);
    ZeroMemory(&peer,sizeof(peer));
}

static DWORD admit(ULONGLONG deadline)
{
    ULONG protocol=0;
    unsigned char version[APP_VERSION_BYTES]={0};
    DWORD error;
    COMMON_RPC_ASYNC_WAIT(error,NULL,common_rpc_remaining_ms(deadline),Client_Connect,
        peer.binding,peer.process,APP_PROTOCOL_VERSION,application,&protocol,version,
        &peer.connection,&peer.generation,&control[BASE_SERVER],&control[BASE_SHUTDOWN],
        &control[BASE_CONSOLE_CLOSE],&control[BASE_TASK_CLOSE]);
    /* A draining endpoint may have unregistered the expected interface. */
    if(error==RPC_S_UNKNOWN_IF) {
        RPC_IF_ID expected;
        error=RpcIfInqId(Client_vdm_service_v75_0_c_ifspec,&expected);
        if(!error)error=common_rpc_classify_interface(peer.binding,&expected,deadline);
    }
    if(error==RPC_S_PROCNUM_OUT_OF_RANGE || error==ERROR_REVISION_MISMATCH ||
        (!error && (protocol!=APP_PROTOCOL_VERSION || memcmp(application,version,sizeof(version))))) {
        fprintf(stderr,"ntvdm client: version mismatch: local protocol=%u app=%s; ",
            APP_PROTOCOL_VERSION,APP_VERSION);
        if(protocol)fprintf(stderr,"broker protocol=%lu app=%.32s\n",protocol,(const char *)version);
        else fprintf(stderr,"broker RPC interface incompatible\n");
        return ERROR_REVISION_MISMATCH;
    }
    if(error)return error;
    if(!peer.connection || !peer.generation)return ERROR_INVALID_DATA;
    return control[BASE_SERVER] && WaitForSingleObject(control[BASE_SERVER],0)==WAIT_TIMEOUT
        ? ERROR_SUCCESS : RPC_S_SERVER_UNAVAILABLE;
}

DWORD OpenNtBaseClientConnectCurrentTimeout(DWORD milliseconds)
{
    if(!milliseconds)return ERROR_TIMEOUT;
    if(peer.connection)return ERROR_ALREADY_EXISTS;
    ULONGLONG deadline=milliseconds==INFINITE ? 0 : GetTickCount64()+milliseconds;
    broker_rpc_scope scope;
    if(!broker_rpc_capture_scope(&scope))return GetLastError();
    DWORD error=ERROR_GEN_FAILURE;
    if(!common_rpc_bind_local(scope.endpoint,&peer.binding)) {
        peer.process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_DUP_HANDLE|SYNCHRONIZE,
            FALSE,GetCurrentProcessId());
        error=peer.process ? admit(deadline) : GetLastError();
    }
    if(error) {
        error=OpenNtBaseClientFailure(error);
        release_binding();
    }
    return error;
}

DWORD OpenNtBaseClientConnectCurrent(void)
{ return OpenNtBaseClientConnectCurrentTimeout(INFINITE); }

static void CALLBACK notify_loss(PTP_CALLBACK_INSTANCE instance,void *context,PTP_WAIT wait,TP_WAIT_RESULT result)
{
    (void)wait;
    if(result==WAIT_OBJECT_0) {
        CallbackMayRunLong(instance);
        on_loss(context);
    }
}

DWORD OpenNtBaseClientWatchBroker(void (*lost)(void *),void *context)
{
    if(!control[BASE_SERVER] || !lost)return ERROR_INVALID_STATE;
    if(watcher)return ERROR_ALREADY_EXISTS;
    watcher=CreateThreadpoolWait(notify_loss,context,NULL);
    if(!watcher)return GetLastError();
    on_loss=lost;
    SetThreadpoolWait(watcher,control[BASE_SERVER],NULL);
    return ERROR_SUCCESS;
}

void OpenNtBaseClientStopBrokerWatch(void)
{
    if(!watcher)return;
    SetThreadpoolWait(watcher,NULL,NULL);
    WaitForThreadpoolWaitCallbacks(watcher,TRUE);
    CloseThreadpoolWait(watcher);
    watcher=NULL;
}

void OpenNtBaseClientDisconnectCurrent(void)
{
    OpenNtBaseClientStopBrokerWatch();
    if(common_rpc_connected(&peer) && WaitForSingleObject(control[BASE_SERVER],0)==WAIT_TIMEOUT) {
        DWORD ignored;
        COMMON_RPC_ASYNC_WAIT(ignored,control[BASE_SERVER],INFINITE,Client_Disconnect,
            peer.binding,peer.process,peer.generation,&peer.connection);
    }
    release_binding();
}

static DWORD duplicate_control(unsigned slot,HANDLE *out)
{
    if(!out)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    DWORD access=SYNCHRONIZE;
    if(slot==BASE_SERVER) {
        if(OpenNtBaseClientFailure(0))return ERROR_INVALID_HANDLE;
        access|=PROCESS_QUERY_LIMITED_INFORMATION;
    }
    if(!control[slot])return slot==BASE_SERVER ? ERROR_INVALID_STATE : ERROR_ACCESS_DENIED;
    return DuplicateHandle(GetCurrentProcess(),control[slot],GetCurrentProcess(),out,access,FALSE,0)
        ? ERROR_SUCCESS : GetLastError();
}

DWORD OpenNtBaseClientWorkerShutdownEvent(HANDLE *out)
{ return duplicate_control(BASE_SHUTDOWN,out); }

DWORD OpenNtBaseClientBrokerProcess(HANDLE *out)
{ return duplicate_control(BASE_SERVER,out); }

DWORD OpenNtBaseClientWorkerControls(HANDLE *server,HANDLE *shutdown,HANDLE *console,HANDLE *wow)
{
    if(!server || !shutdown || !console || !wow)return ERROR_INVALID_PARAMETER;
    *server=*shutdown=*console=*wow=NULL;
    if(!peer.connection || !control[BASE_SERVER] || !control[BASE_SHUTDOWN])return ERROR_INVALID_STATE;
    *server=control[BASE_SERVER];
    *shutdown=control[BASE_SHUTDOWN];
    *console=control[BASE_CONSOLE_CLOSE];
    *wow=control[BASE_TASK_CLOSE];
    return ERROR_SUCCESS;
}

DWORD OpenNtBaseClientObserveDosEvent(const common_dos_observation *fact,BOOL gap,HANDLE stop)
{
    DWORD error;
    if(!common_rpc_connected(&peer) || !fact || !stop)return ERROR_INVALID_PARAMETER;
    if(WaitForSingleObject(stop,0)==WAIT_OBJECT_0)return ERROR_OPERATION_ABORTED;
    COMMON_RPC_ASYNC_WAIT(error,stop,INFINITE,Client_ObserveDosEventAsync,
        COMMON_RPC_PEER(&peer),APP_PROTOCOL_VERSION,application,fact,gap!=FALSE);
    return error;
}

DWORD OpenNtBaseClientReportCurrentConsoleMembers(void)
{
    DWORD count,*members=NULL;
    if(!common_rpc_connected(&peer))return ERROR_INVALID_STATE;
    DWORD error=OpenNtBaseClientFailure(0);
    if(error)return error;
    error=common_console_members_read(32,4096,2,&members,&count);
    if(error==ERROR_BUFFER_OVERFLOW)return ERROR_ARITHMETIC_OVERFLOW;
    if(error)return error==ERROR_GEN_FAILURE ? ERROR_INVALID_HANDLE : error;
    COMMON_RPC_ASYNC_WAIT(error,control[BASE_SERVER],INFINITE,Client_ReportConsoleMembers,
        COMMON_RPC_PEER(&peer),count,members);
    common_console_members_release(members);
    return OpenNtBaseClientFailure(error);
}

DWORD OpenNtBaseClientBindNativeTarget(DWORD request,HANDLE target,HANDLE receipt)
{
    if(!request || !target || !receipt)return ERROR_INVALID_STATE;
    BASE_RETURN(Client_BindNativeTarget,request,target,receipt);
}

DWORD OpenNtBaseClientStartNativeWorker(DWORD type,HANDLE *worker)
{
    DWORD error;
    if(!worker)return ERROR_INVALID_PARAMETER;
    *worker=NULL;
    BASE_CALL(error,Client_StartNativeWorker,type,worker);
    if(error)common_rpc_discard(worker);
    return error;
}

DWORD OpenNtBaseClientRetainFrontendRoot(HANDLE capability,HANDLE *root,DWORD *generation)
{
    DWORD error;
    if(!root || !generation)return ERROR_INVALID_PARAMETER;
    *root=NULL;
    *generation=0;
    BASE_CALL(error,Client_RetainFrontendRoot,capability,root,generation);
    if(error) {
        common_rpc_discard(root);
        *generation=0;
    }
    return error;
}

DWORD OpenNtBaseClientRequestFrontend(HANDLE capability)
{ BASE_RETURN(Client_RequestFrontend,capability); }

static DWORD request_exit(DWORD scope)
{
    DWORD error;
    BASE_WAIT(error,Client_RequestParticipantExit,scope);
    return error;
}

DWORD OpenNtBaseClientRequestParticipantExit(void)
{ return request_exit(OPENNT_EXIT_PARTICIPANT); }

DWORD OpenNtBaseClientRequestConsoleExit(void)
{ return request_exit(OPENNT_EXIT_CONSOLE); }

/* HTASK is local to WOW. Keep the ticket valid only until ExitVDM or
 * retirement, even for a close already dequeued at the service. */
typedef struct task_link {
    struct task_link *next;
    uint64_t ticket;
    ULONG task;
    USHORT handle;
} task_link;
static SRWLOCK task_lock=SRWLOCK_INIT;
static task_link *tasks;

static void remove_task(ULONG task,uint64_t ticket)
{
    AcquireSRWLockExclusive(&task_lock);
    task_link **slot=&tasks;
    while(*slot) {
        task_link *item=*slot;
        if(ticket ? ticket==item->ticket : task==item->task || task==(ULONG)-1) {
            *slot=item->next;
            HeapFree(GetProcessHeap(),0,item);
        } else slot=&item->next;
    }
    ReleaseSRWLockExclusive(&task_lock);
}

void OpenNtBaseClientForgetWowTask(ULONG task)
{ remove_task(task,0); }

DWORD WINAPI OpenNtBaseClientFindWowTask(uint64_t ticket,USHORT *handle)
{
    if(!ticket || !handle)return ERROR_INVALID_PARAMETER;
    AcquireSRWLockShared(&task_lock);
    task_link *entry=tasks;
    while(entry && entry->ticket!=ticket)entry=entry->next;
    *handle=entry ? entry->handle : 0;
    ReleaseSRWLockShared(&task_lock);
    return *handle ? ERROR_SUCCESS : ERROR_NOT_FOUND;
}

DWORD WINAPI OpenNtBaseClientBindWowTask(ULONG task,USHORT handle,uint64_t *ticket)
{
    if(!ticket || !handle)return ERROR_INVALID_PARAMETER;
    *ticket=0;
    if(!common_rpc_connected(&peer))return ERROR_ACCESS_DENIED;
    task_link *entry=HeapAlloc(GetProcessHeap(),0,sizeof(*entry));
    if(!entry)return ERROR_NOT_ENOUGH_MEMORY;
    DWORD error;
    hyper id=0;
    BASE_WAIT(error,Client_BindWowTask,task,handle,&id);
    if(error || !id) {
        HeapFree(GetProcessHeap(),0,entry);
        return error ? error : ERROR_INVALID_DATA;
    }
    entry->ticket=id;
    entry->task=task;
    entry->handle=handle;
    AcquireSRWLockExclusive(&task_lock);
    entry->next=tasks;
    tasks=entry;
    ReleaseSRWLockExclusive(&task_lock);
    *ticket=id;
    return ERROR_SUCCESS;
}

DWORD WINAPI OpenNtBaseClientRetireWowTask(uint64_t ticket)
{
    if(!ticket)return ERROR_INVALID_PARAMETER;
    remove_task(0,ticket);
    if(!common_rpc_connected(&peer))return ERROR_ACCESS_DENIED;
    DWORD error;
    BASE_WAIT(error,Client_RetireWowTask,(hyper)ticket);
    return error;
}

DWORD WINAPI OpenNtBaseClientFailWowTaskClose(uint64_t ticket)
{
    if(!ticket)return ERROR_INVALID_PARAMETER;
    if(!common_rpc_connected(&peer))return ERROR_ACCESS_DENIED;
    DWORD error;
    BASE_WAIT(error,Client_FailWowTaskClose,(hyper)ticket);
    return error;
}

DWORD OpenNtBaseClientTakeWowTaskClose(uint64_t *ticket)
{
    if(!ticket)return ERROR_INVALID_PARAMETER;
    *ticket=0;
    if(!common_rpc_connected(&peer))return ERROR_ACCESS_DENIED;
    DWORD error;
    hyper id=0;
    BASE_WAIT(error,Client_TakeWowTaskClose,&id);
    if(!error)*ticket=id;
    return error;
}
