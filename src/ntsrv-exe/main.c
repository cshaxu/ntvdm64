#include "service.h"
#include <stdio.h>
#include "ntsrv-exe/opennt/include/base_service.h"
#include "ntsrv-exe/transport/rpc_security.h"
#include "ntsrv-exe/idle_policy.h"
#include "common/protocol/version_interface.h"
#include "lib-win32/handle/duplicate_interface.h"

static OPENNT_BASE_SERVICE *service;
static common_base_srv_broker_rpc_scope rpc_scope;
static const byte version[APP_VERSION_BYTES]=APP_VERSION;
static SRWLOCK idle_lock=SRWLOCK_INIT;
static BASESRV_IDLE_POLICY idle;
static HANDLE changed;

static RPC_STATUS RPC_ENTRY authorize(RPC_IF_HANDLE interface_id,void *binding)
{
    (void)interface_id;
    return broker_rpc_authorize(&rpc_scope,binding);
}

static void WINAPI signal_change(void *event)
{
    SetEvent(event);
}

/* Only an authenticated Connect competes with expiry. Never take idle_lock
 * in the service's notification callback, which may run under its lock. */
static DWORD serve(void)
{
    HANDLE events[]={changed,OpenNtBaseServiceFrontendLifetimeChanged(service)};
    for(;;){
        DWORD error=OpenNtBaseServiceReconcileFrontends(service);
        if(error)return error;
        AcquireSRWLockExclusive(&idle_lock);
        BOOL empty=OpenNtBaseServiceIsEmpty(service);
        ULONGLONG now=GetTickCount64();
        basesrv_idle_arm(&idle,now,empty);
        int action=basesrv_idle_expire(&idle,now,empty);
        DWORD timeout=action==BASESRV_IDLE_REARM ? (DWORD)(idle.deadline-now) : INFINITE;
        ReleaseSRWLockExclusive(&idle_lock);
        if(action==BASESRV_IDLE_STOP)return 0;
        if(WaitForMultipleObjects(ARRAYSIZE(events),events,FALSE,timeout)==WAIT_FAILED)
            return GetLastError();
    }
}

int main(int argc,char **argv)
{
    RPC_IF_HANDLE api=Server_vdm_service_v83_0_s_ifspec;
    if(argc!=2 || !common_base_srv_broker_parse_startup_id(argv[1]))return ERROR_INVALID_PARAMETER;
    if(!common_base_srv_broker_rpc_capture_scope(&rpc_scope))return GetLastError();
    DWORD error=RpcServerUseProtseqEpW((RPC_WSTR)L"ncalrpc",RPC_C_PROTSEQ_MAX_REQS_DEFAULT,
        (RPC_WSTR)rpc_scope.endpoint,NULL);
    if(error)return error;
    changed=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!changed)return GetLastError();
    service=OpenNtBaseServiceStart();
    if(!service || !OpenNtBaseServiceConfigureEmptyNotify(service,signal_change,changed))
        return ERROR_INVALID_STATE;
    error=RpcServerRegisterAuthInfoW(NULL,RPC_C_AUTHN_WINNT,NULL,NULL);
    if(!error)error=RpcServerRegisterIfEx(api,NULL,NULL,
        RPC_IF_ALLOW_LOCAL_ONLY|RPC_IF_ALLOW_SECURE_ONLY,RPC_C_LISTEN_MAX_CALLS_DEFAULT,authorize);
    if(!error){
        error=RpcServerListen(1,RPC_C_LISTEN_MAX_CALLS_DEFAULT,TRUE);
        if(!error){
            puts("basesrv: listening");
            fflush(stdout);
            error=serve();
            RpcMgmtStopServerListening(NULL);
            RpcMgmtWaitServerListen();
        }
        RpcServerUnregisterIf(api,NULL,TRUE);
    }
    if(!OpenNtBaseServiceStop(service))return error ? error : ERROR_BUSY;
    CloseHandle(changed);
    return error;
}

static error_status_t finish(PRPC_ASYNC_STATE call,DWORD result)
{
    return RpcAsyncCompleteCall(call,&result);
}

#define RPC_CALL PRPC_ASYNC_STATE call,handle_t binding
#define VERSION DWORD protocol,byte application_version[32]
#define VISITOR RPC_CALL,HANDLE process,VERSION
#define PEER_ARGS handle_t binding,VDM_CONNECTION connection,HANDLE process,DWORD generation
#define PEER PRPC_ASYNC_STATE call,PEER_ARGS
#define ROOT PEER,common_frontend_key key

static DWORD verify_version(VERSION)
{
    return protocol==APP_PROTOCOL_VERSION && !memcmp(application_version,version,sizeof(version))
        ? 0 : ERROR_REVISION_MISMATCH;
}
static DWORD visitor(handle_t binding,HANDLE process,VERSION,DWORD *pid)
{
    DWORD error=broker_rpc_peer_process(&rpc_scope,binding,process,pid);
    return error ? error : verify_version(protocol,application_version);
}
#define VISIT visitor(binding,process,protocol,application_version,&pid)

error_status_t Server_Connect(VISITOR,DWORD *server_protocol,byte server_version[32],
    VDM_CONNECTION *connection,DWORD *generation,HANDLE *server,HANDLE *shutdown,
    HANDLE *console_close,HANDLE *wow_task_close)
{
    DWORD pid,error=VISIT;
    *server_protocol=APP_PROTOCOL_VERSION;
    memcpy(server_version,version,sizeof(version));
    *generation=0;
    *connection=NULL;
    *server=*shutdown=*console_close=*wow_task_close=NULL;
    if(error)return finish(call,error);
    AcquireSRWLockExclusive(&idle_lock);
    error=basesrv_idle_connect(&idle);
    ReleaseSRWLockExclusive(&idle_lock);
    if(error)return finish(call,error);
    OPENNT_BASE_CONNECTION *peer=NULL;
    DWORD ticket=0;
    *server=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,GetCurrentProcessId());
    if(!*server)error=GetLastError();
    if(!error)error=OpenNtBaseServiceConnect(service,process,&peer,&ticket);
    if(!error)error=OpenNtBaseServiceConnectionControls(peer,pid,ticket,shutdown,console_close,wow_task_close);
    if(error){
        if(peer)OpenNtBaseServiceDisconnect(peer);
        if(*server)CloseHandle(*server);
        *server=NULL;
    }else{
        *connection=peer;
        *generation=ticket;
    }
    AcquireSRWLockExclusive(&idle_lock);
    --idle.pending;
    ReleaseSRWLockExclusive(&idle_lock);
    SetEvent(changed);
    return finish(call,error);
}

void __RPC_USER VDM_CONNECTION_rundown(VDM_CONNECTION connection)
{
    OpenNtBaseServiceDisconnect(connection);
    SetEvent(changed);
}

static DWORD authenticate(PEER_ARGS,DWORD *pid)
{
    DWORD error=broker_rpc_peer_process(&rpc_scope,binding,process,pid);
    if(error)return error;
    return OpenNtBaseServicePeer(connection,*pid,generation) ? 0 : ERROR_ACCESS_DENIED;
}

error_status_t Server_Disconnect(RPC_CALL,HANDLE process,DWORD generation,VDM_CONNECTION *connection)
{
    DWORD pid,error=authenticate(binding,*connection,process,generation,&pid);
    if(!error){
        error=OpenNtBaseServiceDisconnect(*connection);
        *connection=NULL;
        SetEvent(changed);
    }
    return finish(call,error);
}

#define AUTH DWORD pid,error=authenticate(binding,connection,process,generation,&pid)
#define OWNER connection,pid,generation
#define FORWARD(method,...) do { \
    AUTH; \
    if(!error)error=OpenNtBaseService##method(OWNER,__VA_ARGS__); \
    return finish(call,error); \
} while(0)

error_status_t Server_RequestParticipantExit(PEER,DWORD action)
{ FORWARD(RequestParticipantExit,action); }
error_status_t Server_StartFrontend(PEER,hyper window,DWORD borrowed,HANDLE *root,HANDLE *cap,HANDLE *restored)
{ FORWARD(StartFrontend,window,borrowed,root,cap,restored); }
error_status_t Server_JoinFrontend(PEER,HANDLE frontend,HANDLE execution,HANDLE *root,DWORD *ticket)
{ FORWARD(JoinFrontend,frontend,execution,root,ticket); }
error_status_t Server_AcquireConsoleContext(PEER,HANDLE frontend,HANDLE *cap)
{ FORWARD(AcquireConsoleContext,frontend,cap); }
error_status_t Server_FrontendStartupResult(PEER,HANDLE cap,DWORD status)
{ FORWARD(FrontendStartupResult,cap,status); }
error_status_t Server_WaitFrontendConsoleRestored(PEER)
{
    AUTH;
    return finish(call,error ? error : OpenNtBaseServiceWaitFrontendConsoleRestored(OWNER));
}
error_status_t Server_ReportConsoleMembers(PEER,DWORD count,DWORD *ids)
{ FORWARD(ReportConsoleMembers,count,ids); }
error_status_t Server_WorkerFrontendCapability(PEER,HANDLE *cap)
{ FORWARD(WorkerFrontendCapability,cap); }
error_status_t Server_RequestFrontend(PEER,HANDLE cap)
{ FORWARD(RequestFrontend,cap); }
error_status_t Server_RegisterFrontendRoot(PEER,HANDLE cap,common_frontend_key *key,HANDLE *event)
{ FORWARD(RegisterFrontendRoot,cap,key,event); }
error_status_t Server_RegisterEmbeddedFrontend(PEER,hyper vm,hyper incarnation,
    common_frontend_key *key,HANDLE *notification,HANDLE *event)
{
    common_protocol_frontend_location location={vm,incarnation};
    FORWARD(RegisterEmbeddedFrontend,&location,key,notification,event);
}

#define NATIVE_ROOT AUTH; if(!error)error=OpenNtBaseServiceValidateNativeFrontend(OWNER,&key)
error_status_t Server_RegisterFrontendLease(ROOT,hyper window,DWORD creator,DWORD borrowed,HANDLE restored)
{
    NATIVE_ROOT;
    if(!error)error=OpenNtBaseServiceRegisterFrontendLease(OWNER,window,creator,borrowed,restored);
    return finish(call,error);
}
error_status_t Server_FrontendJoinCandidate(ROOT,DWORD *nonce,DWORD *candidate)
{
    NATIVE_ROOT;
    if(!error)error=OpenNtBaseServiceFrontendJoinCandidate(OWNER,nonce,candidate);
    return finish(call,error);
}
error_status_t Server_FrontendJoinDecision(ROOT,DWORD nonce,DWORD same)
{
    NATIVE_ROOT;
    if(!error)error=OpenNtBaseServiceFrontendJoinDecision(OWNER,nonce,same);
    return finish(call,error);
}
error_status_t Server_FrontendNotice(ROOT,DWORD action)
{
    AUTH;
    if(!error && (action==COMMON_PROTOCOL_FE_NOTICE_QUIESCED || action==COMMON_PROTOCOL_FE_NOTICE_RESTORED || action==COMMON_PROTOCOL_FE_NOTICE_READY))
        error=OpenNtBaseServiceValidateNativeFrontend(OWNER,&key);
    if(!error)switch(action){
    case COMMON_PROTOCOL_FE_NOTICE_DETACHED:error=OpenNtBaseServiceFrontendIoDisconnectedInstance(OWNER,&key);break;
    case COMMON_PROTOCOL_FE_NOTICE_CLOSE:error=OpenNtBaseServiceCloseFrontendInstance(OWNER,&key);break;
    case COMMON_PROTOCOL_FE_NOTICE_UNREGISTER:error=OpenNtBaseServiceUnregisterFrontendInstance(OWNER,&key);break;
    case COMMON_PROTOCOL_FE_NOTICE_QUIESCED:error=OpenNtBaseServiceFrontendCloseQuiesced(OWNER);break;
    case COMMON_PROTOCOL_FE_NOTICE_RESTORED:error=OpenNtBaseServiceFrontendConsoleRestored(OWNER);break;
    case COMMON_PROTOCOL_FE_NOTICE_READY:error=OpenNtBaseServiceFrontendLeaseReady(OWNER);break;
    default:error=ERROR_INVALID_PARAMETER;
    }
    return finish(call,error);
}
error_status_t Server_RetireWorkerlessFrontend(ROOT,DWORD *retired)
{ FORWARD(RetireFrontendInstance,&key,retired); }
error_status_t Server_FrontendRequest(ROOT,DWORD *request,HANDLE *worker)
{ FORWARD(FrontendRequestInstance,&key,request,worker); }
error_status_t Server_AttachFrontendRequest(ROOT,DWORD request,HANDLE channel,HANDLE ready)
{ FORWARD(AttachFrontendRequestInstance,&key,request,channel,ready); }
error_status_t Server_WaitFrontend(PEER,HANDLE *channel,HANDLE *frontend,DWORD *ticket,HANDLE *ready)
{ FORWARD(WaitFrontend,channel,frontend,ticket,ready); }
error_status_t Server_WorkerIoCheckpoint(PEER,DWORD reason,DWORD request,DWORD *decision)
{ FORWARD(WorkerIoCheckpoint,reason,request,decision); }
error_status_t Server_WorkerIoTransition(PEER,DWORD action)
{ FORWARD(WorkerIoTransition,action); }

error_status_t Server_StartNativeWorker(PEER,DWORD type,HANDLE *worker)
{ FORWARD(StartNativeWorker,type,worker); }
error_status_t Server_OpenNativeBackend(PEER,HANDLE *release)
{
    AUTH;
    if(!error)error=OpenNtBaseServiceRegisterNativeBackend(OWNER,NULL);
    if(!error)error=OpenNtBaseServiceWorkerIoReleaseEvent(OWNER,release);
    return finish(call,error);
}
error_status_t Server_RegisterNativeBackend(PEER,HANDLE frontend)
{ FORWARD(RegisterNativeBackend,frontend); }
error_status_t Server_SubmitNativeRequest(PEER,DWORD operation,HANDLE frontend,
    VDM_NATIVE *start,HANDLE *target,HANDLE *receipt,DWORD *request)
{ FORWARD(SubmitNativeRequest,operation,frontend,start,target,receipt,request); }
error_status_t Server_GetNextNativeCommand(PEER_ARGS,VDM_NATIVE *start,HANDLE *caller,
    HANDLE *execution,HANDLE *frontend,DWORD *request,DWORD *ticket)
{
    AUTH;
    return error ? error : OpenNtBaseServiceGetNextNativeCommand(OWNER,start,caller,
        execution,frontend,request,ticket);
}
error_status_t Server_BindNativeTarget(PEER,DWORD request,HANDLE target,HANDLE receipt)
{ FORWARD(BindNativeTarget,request,target,receipt); }
error_status_t Server_NativeStartupResult(PEER,DWORD ticket,DWORD request,DWORD status,
    HANDLE target,HANDLE receipt)
{ FORWARD(NativeStartupResult,ticket,request,status,target,receipt); }
error_status_t Server_CompleteWorkerChannel(PEER,DWORD request,DWORD code,DWORD io_error,DWORD flags)
{ FORWARD(CompleteNativeRequest,request,code,io_error,flags); }
error_status_t Server_FinishNativeRequest(PEER,DWORD request,DWORD *code,DWORD *completed)
{ FORWARD(FinishNativeRequest,request,code,completed); }

error_status_t Server_First(PEER,DWORD *first)
{ FORWARD(First,first); }
static DWORD copy_attachment(HANDLE source,HANDLE *out)
{
    HANDLE self=GetCurrentProcess();
    *out=NULL;
    return source ? lib_win32_handle_duplicate(self,source,self,out) : 0;
}
error_status_t Server_Check(PEER,VDM_CHECK *input,DWORD nf,HANDLE *files,DWORD np,HANDLE *pipes,
    HANDLE *parent,DWORD *receipt,VDM_CHECK_RESULT *output)
{
    AUTH;
    HANDLE streams[3]={0},event=NULL;
    uint32_t token=0;
    for(unsigned i=0;!error && i<3;i++){
        DWORD slot=input->streams[i];
        if(!slot)continue;
        if(slot<=nf && files)streams[i]=files[slot-1];
        else if(slot>3 && slot<=3+np && pipes)streams[i]=pipes[slot-4];
        if(!streams[i])error=ERROR_INVALID_HANDLE;
    }
    if(!error)error=OpenNtBaseServiceCheck(OWNER,input,streams,output,&event,&token);
    if(!error)error=copy_attachment(event,parent);
    *receipt=error ? 0 : token;
    return finish(call,error);
}
error_status_t Server_StartVdmWorker(PEER,DWORD chars,WCHAR *environment,DWORD show,
    HANDLE frontend,HANDLE *worker,HANDLE *parent,DWORD *receipt)
{
    AUTH;
    *worker=*parent=NULL;
    *receipt=0;
    if(!error)error=OpenNtBaseServiceStartVdmWorker(OWNER,chars,environment,show,frontend,worker,parent,receipt);
    return finish(call,error);
}
error_status_t Server_Get(PEER,VDM_GET *input,HANDLE *wait,HANDLE *pipes,HANDLE *files,
    VDM_GET_RESULT *output)
{
    DWORD pid,error=broker_rpc_peer_process(&rpc_scope,binding,process,&pid),count=0;
    HANDLE streams[3]={0},borrowed=NULL;
    *wait=NULL;
    ZeroMemory(output,sizeof(*output));
    if(!error)error=OpenNtBaseServiceGet(OWNER,input,output,&borrowed,streams,&count);
    if(!error)error=copy_attachment(borrowed,wait);
    /* Each RPC slot consumes its own reference, even when several streams
     * shared a single receipt. Keep only first occurrences on failure. */
    for(unsigned i=0;i<3;i++){
        pipes[i]=files[i]=NULL;
        for(unsigned j=0;j<i && streams[i];j++)if(streams[j]==streams[i]){
            streams[i]=NULL;
            if(!error)error=copy_attachment(streams[j],&streams[i]);
            break;
        }
    }
    for(unsigned i=0;i<3;i++)if(streams[i]){
        if(error)CloseHandle(streams[i]);
        else if(GetFileType(streams[i])==FILE_TYPE_PIPE)pipes[i]=streams[i];
        else files[i]=streams[i];
    }
    if(error){
        if(*wait)CloseHandle(*wait);
        *wait=NULL;
        common_base_srv_release_get_command(output);
    }
    return finish(call,error);
}
error_status_t Server_Exit(PEER,DWORD wow,DWORD task,DWORD *close_wait)
{
    AUTH;
    BOOL close=FALSE;
    if(!error)error=OpenNtBaseServiceExit(OWNER,wow,task,&close);
    *close_wait=close;
    return finish(call,error);
}
error_status_t Server_ExitCode(PEER,DWORD receipt,DWORD *code)
{ FORWARD(ExitCode,receipt,code); }
error_status_t Server_Reenter(PEER,DWORD increment)
{ FORWARD(Reenter,increment); }
error_status_t Server_RegisterWowExec(PEER,DWORD window)
{ FORWARD(RegisterWowExec,window); }
error_status_t Server_WowStarted(PEER,DWORD task)
{ FORWARD(WowStarted,task); }
error_status_t Server_WowStartup(PEER,DWORD receipt,HANDLE *event,DWORD *started)
{
    AUTH;
    BOOL ready=FALSE;
    *event=NULL;
    if(!error)error=OpenNtBaseServiceWowStartup(OWNER,receipt,event,&ready);
    *started=ready;
    return finish(call,error);
}
error_status_t Server_BindWowTask(PEER,DWORD task,USHORT htask,hyper *identity)
{
    AUTH;
    uint64_t id=0;
    if(!error)error=OpenNtBaseServiceBindWowTask(OWNER,task,htask,&id);
    *identity=id;
    return finish(call,error);
}
error_status_t Server_RetireWowTask(PEER,hyper identity)
{ FORWARD(RetireWowTask,identity); }
error_status_t Server_TakeWowTaskClose(PEER,hyper *identity)
{
    AUTH;
    uint64_t id=0;
    if(!error)error=OpenNtBaseServiceTakeWowTaskClose(OWNER,&id);
    *identity=id;
    return finish(call,error);
}
error_status_t Server_FailWowTaskClose(PEER,hyper identity)
{ FORWARD(FailWowTaskClose,identity); }

error_status_t Server_ObserveDosEventAsync(PEER,VERSION,const common_dos_observation *fact,DWORD gap)
{
    AUTH;
    if(!error)error=verify_version(protocol,application_version);
    if(!error)error=OpenNtBaseServiceObserveDosEvent(OWNER,fact,gap);
    return finish(call,error);
}
error_status_t Server_ObserveNativeCreationAsync(VISITOR,HANDLE child,DWORD flags)
{
    DWORD pid,error=VISIT;
    if(!error)error=OpenNtBaseServiceObserveNativeCreation(service,process,child,flags);
    return finish(call,error);
}
error_status_t Server_TaskSnapshot(VISITOR,DWORD *count,DTASKMGR_WORKER **entries)
{
    DWORD pid,error=VISIT;
    uint32_t n=0;
    uint64_t epoch;
    *entries=NULL;
    if(!error)error=OpenNtBaseServiceSnapshotCopy(service,&epoch,entries,&n);
    *count=n;
    return finish(call,error);
}
error_status_t Server_WorkerTaskTrace(VISITOR,DTASKMGR_KEY *key,DWORD *coverage,
    DWORD *count,WORKER_TRACE_NODE **entries)
{
    DWORD pid,error=VISIT;
    uint32_t flags=0,n=0;
    *entries=NULL;
    if(!error)error=OpenNtBaseServiceTaskTrace(service,key,&flags,entries,&n);
    *coverage=flags;
    *count=n;
    return finish(call,error);
}
error_status_t Server_CloseManagementNode(VISITOR,DTASKMGR_KEY *key)
{
    DWORD pid,error=VISIT;
    if(!error)error=OpenNtBaseServiceCloseManagementNode(service,key);
    return finish(call,error);
}
