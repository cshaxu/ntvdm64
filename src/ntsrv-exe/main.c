/* Standalone BaseSrv RPC endpoints. Client identity is checked before dispatch. */
#include "lib-win32/handle/duplicate.h"
#include <windows.h>
#include <rpc.h>
#include <rpcasync.h>
#include <stdio.h>
#include <stdlib.h>
#include "service.h"
#include "ntsrv-exe/transport/rpc_security.h"
#include <vdmapi.h>
#include "ntsrv-exe/opennt/include/base_service.h"
#include "common/protocol/version.h"
#include "common/protocol/frontend_protocol.h"
#include "ntsrv-exe/idle_policy.h"
static broker_rpc_scope scope;
static OPENNT_BASE_SERVICE *service;
static SRWLOCK idle_lock=SRWLOCK_INIT;
static HANDLE idle_timer;
static BASESRV_IDLE_POLICY idle_policy;

static error_status_t reply(PRPC_ASYNC_STATE async,DWORD result)
{
    RpcAsyncCompleteCall(async,&result);
    return RPC_S_OK;
}

/* MIDL checks each signature. Output ownership and any rollback stay at the entry. */
#define PARTICIPANT PRPC_ASYNC_STATE async,handle_t binding,VDM_CONNECTION connection,HANDLE process,ULONG generation
#define REQUIRE_PEER() DWORD pid,error=broker_rpc_peer_process(&scope,binding,process,&pid); \
    if(error)return reply(async,error)
#define REQUEST(method,...) do { REQUIRE_PEER(); \
    return reply(async,OpenNtBaseService##method(connection,pid,generation,__VA_ARGS__)); \
} while(0)

static void fatal(PCSTR operation,DWORD error)
{
    fprintf(stderr,"ntsrv: fatal %s: %lu\n",operation,error);
    TerminateProcess(GetCurrentProcess(),error ? error : ERROR_GEN_FAILURE);
    abort();
}

static void arm_timer(ULONGLONG delay)
{
    LARGE_INTEGER due;
    due.QuadPart=-(LONGLONG)delay*10000;
    if(!SetWaitableTimer(idle_timer,&due,0,NULL,NULL,FALSE))fatal("SetWaitableTimer",GetLastError());
}

/* Admission cancels the deadline. A late timer signal must check the new deadline. */
static void check_empty(BOOL leaving)
{
    AcquireSRWLockExclusive(&idle_lock);
    if(leaving)--idle_policy.pending;
    if(!idle_policy.deadline && !idle_policy.pending && !idle_policy.stopping &&
       basesrv_idle_arm(&idle_policy,GetTickCount64(),OpenNtBaseServiceIsEmpty(service)))
        arm_timer(BASESRV_EMPTY_GRACE_MS);
    ReleaseSRWLockExclusive(&idle_lock);
}

static void WINAPI worker_exit(void *unused)
{
    (void)unused;
    check_empty(FALSE);
}

static void listen_until_empty(void)
{
    HANDLE waits[]={idle_timer,OpenNtBaseServiceFrontendLifetimeChanged(service)};
    check_empty(FALSE);
    for(;;) {
        DWORD error=OpenNtBaseServiceReconcileFrontends(service);
        if(error)fatal("frontend reconciliation",error);
        DWORD event=WaitForMultipleObjects(ARRAYSIZE(waits),waits,FALSE,INFINITE);
        if(event==WAIT_OBJECT_0+1)continue;
        if(event!=WAIT_OBJECT_0)fatal("lifetime wait",GetLastError());
        AcquireSRWLockExclusive(&idle_lock);
        ULONGLONG now=GetTickCount64();
        BOOL expired=!idle_policy.pending && idle_policy.deadline && now>=idle_policy.deadline;
        BASESRV_IDLE_DECISION decision=basesrv_idle_expire(&idle_policy,now,
            expired && OpenNtBaseServiceIsEmpty(service));
        if(decision==BASESRV_IDLE_REARM)arm_timer(idle_policy.deadline-now);
        ReleaseSRWLockExclusive(&idle_lock);
        if(decision==BASESRV_IDLE_STOP)return;
    }
}

static RPC_STATUS RPC_ENTRY authorize(RPC_IF_HANDLE interfaceId,void *binding)
{
    (void)interfaceId;
    return broker_rpc_authorize(&scope,binding);
}

int main(int argc,char **argv)
{
    if(argc>1 && (argc!=2 || !broker_parse_startup_id(argv[1])))return ERROR_INVALID_PARAMETER;
    if(!broker_rpc_capture_scope(&scope))return GetLastError();
    RPC_IF_HANDLE api=Server_vdm_service_v77_0_s_ifspec;
    RPC_STATUS status=RpcServerUseProtseqEpW((RPC_WSTR)L"ncalrpc",RPC_C_PROTSEQ_MAX_REQS_DEFAULT,
        (RPC_WSTR)scope.endpoint,NULL);
    if(!status)status=RpcServerRegisterAuthInfoW(NULL,RPC_C_AUTHN_WINNT,NULL,NULL);
    if(status)return status;
    service=OpenNtBaseServiceStart();
    if(!service)return GetLastError() ? GetLastError() : ERROR_NOT_ENOUGH_MEMORY;
    idle_timer=CreateWaitableTimerW(NULL,FALSE,NULL);
    if(!idle_timer || !OpenNtBaseServiceConfigureEmptyNotify(service,worker_exit,NULL))status=GetLastError();
    else status=RpcServerRegisterIf3(api,NULL,NULL,RPC_IF_ALLOW_SECURE_ONLY|RPC_IF_ALLOW_LOCAL_ONLY,
        RPC_C_LISTEN_MAX_CALLS_DEFAULT,(unsigned)-1,authorize,NULL);
    if(!status) {
        status=RpcServerListen(1,RPC_C_LISTEN_MAX_CALLS_DEFAULT,TRUE);
        if(!status) {
            fwprintf(stdout,L"basesrv: listening on %ls\n",scope.endpoint);
            fflush(stdout);
            listen_until_empty();
            if((status=RpcMgmtStopServerListening(NULL)))fatal("stop",status);
            if((status=RpcMgmtWaitServerListen()))fatal("drain",status);
        }
        RPC_STATUS drain=RpcServerUnregisterIf(api,NULL,TRUE);
        if(!status)status=drain;
    }
    if(idle_timer)CloseHandle(idle_timer);
    return OpenNtBaseServiceStop(service) ? status : ERROR_BUSY;
}

static const unsigned char version[APP_VERSION_BYTES]=APP_VERSION;
static DWORD identify(handle_t binding,HANDLE process,ULONG protocol,const unsigned char *app,DWORD *pid)
{
    DWORD error=broker_rpc_peer_process(&scope,binding,process,pid);
    if(error)return error;
    return protocol==APP_PROTOCOL_VERSION && app && !memcmp(app,version,sizeof(version))
        ? 0 : ERROR_REVISION_MISMATCH;
}

void __RPC_USER VDM_CONNECTION_rundown(VDM_CONNECTION connection)
{
    if(OpenNtBaseServiceDisconnect(connection))RaiseFailFastException(NULL,NULL,0);
    check_empty(FALSE);
    fputs("basesrv: connection rundown completed\n",stderr);
    fflush(stderr);
}
error_status_t Server_Connect(PRPC_ASYNC_STATE async,handle_t binding,HANDLE process,ULONG protocol,
    unsigned char application_version[32],ULONG *server_protocol,
    unsigned char server_version[32],VDM_CONNECTION *connection,ULONG *generation,
    HANDLE *server,HANDLE *shutdown,HANDLE *console_close,HANDLE *wow_task_close)
{
    *connection=NULL;
    *generation=0;
    *server=*shutdown=*console_close=*wow_task_close=NULL;
    *server_protocol=APP_PROTOCOL_VERSION;
    memcpy(server_version,version,sizeof(version));
    AcquireSRWLockExclusive(&idle_lock);
    DWORD status=basesrv_idle_connect(&idle_policy);
    if(!status && !CancelWaitableTimer(idle_timer))fatal("CancelWaitableTimer",GetLastError());
    ReleaseSRWLockExclusive(&idle_lock);
    if(status)return reply(async,status);
    __try {
        DWORD pid;
        status=identify(binding,process,protocol,application_version,&pid);
        if(status==ERROR_REVISION_MISMATCH)
            fprintf(stderr,"basesrv: version mismatch: local protocol=%u app=%s; peer protocol=%lu app=%.32s\n",
                APP_PROTOCOL_VERSION,APP_VERSION,protocol,(const char *)application_version);
        if(status)__leave;
        status=OpenNtBaseServiceConnect(service,process,(OPENNT_BASE_CONNECTION **)connection,generation);
        if(status)__leave;
        status=OpenNtBaseServiceConnectionControls(*connection,pid,*generation,shutdown,console_close,wow_task_close);
        if(!status && !DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),
            server,SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,0))status=GetLastError();
        if(status) {
            HANDLE *controls[]={shutdown,console_close,wow_task_close};
            for(unsigned i=0;i<ARRAYSIZE(controls);i++) {
                if(*controls[i])CloseHandle(*controls[i]);
                *controls[i]=NULL;
            }
            VDM_CONNECTION_rundown(*connection);
            *connection=NULL;
            *generation=0;
        }
    } __finally {
        check_empty(TRUE);
    }
    return reply(async,status);
}
error_status_t Server_SubmitNativeRequest(PARTICIPANT,ULONG operation,HANDLE frontend,VDM_NATIVE *start,
    HANDLE *target,HANDLE *receipt,ULONG *request)
{
    if(!target || !receipt || !request)return reply(async,ERROR_INVALID_PARAMETER);
    *target=*receipt=NULL;*request=0;
    REQUEST(SubmitNativeRequest,operation,
        frontend,start,target,receipt,request);
}
error_status_t Server_FinishNativeRequest(PARTICIPANT,ULONG request,ULONG *exit_code,ULONG *target_completed)
{
    if(!exit_code || !target_completed)return reply(async,ERROR_INVALID_PARAMETER);
    *exit_code=*target_completed=0;
    REQUEST(FinishNativeRequest,request,exit_code,target_completed);
}
error_status_t Server_StartVdmWorker(PARTICIPANT,ULONG characters,WCHAR *environment,
    ULONG show,HANDLE frontend,HANDLE *worker,HANDLE *parent,ULONG *receipt)
{
    if(!worker || !parent || !receipt)return reply(async,ERROR_INVALID_PARAMETER);
    *worker=*parent=NULL;*receipt=0;
    REQUEST(StartVdmWorker,characters,environment,show,frontend,worker,parent,receipt);
}
error_status_t Server_StartNativeWorker(PARTICIPANT,ULONG native_type,HANDLE *worker)
{
    if(!worker)return reply(async,ERROR_INVALID_PARAMETER);
    *worker=NULL;
    REQUEST(StartNativeWorker,native_type,worker);
}
error_status_t Server_StartFrontend(PARTICIPANT,LONGLONG window,ULONG borrowed,
    HANDLE *root,HANDLE *capability,HANDLE *restored)
{
    if(!root || !capability || !restored)return reply(async,ERROR_INVALID_PARAMETER);
    *root=*capability=*restored=NULL;
    if(borrowed>1)return reply(async,ERROR_INVALID_PARAMETER);
    REQUEST(StartFrontend,(uint64_t)window,borrowed!=0,root,capability,restored);
}
error_status_t Server_FrontendStartupResult(PARTICIPANT,HANDLE capability,ULONG status)
{
    REQUEST(FrontendStartupResult,
        capability,status);
}
error_status_t Server_WaitFrontendConsoleRestored(PARTICIPANT)
{
    REQUIRE_PEER();
    return reply(async,OpenNtBaseServiceWaitFrontendConsoleRestored(connection,pid,generation));
}
error_status_t Server_TaskSnapshot(PRPC_ASYNC_STATE async,handle_t binding,HANDLE process,ULONG protocol,
    unsigned char application_version[32],ULONG *count,DTASKMGR_WORKER **entries)
{
    DWORD pid,error;
    uint32_t actual=0;
    uint64_t service_epoch;
    if(!count || !entries)return reply(async,ERROR_INVALID_PARAMETER);
    *count=0; *entries=NULL;
    error=identify(binding,process,protocol,application_version,&pid);
    if(!error)error=OpenNtBaseServiceSnapshotCopy(service,&service_epoch,entries,&actual);
    if(!error)*count=actual;
    return reply(async,error);
}
error_status_t Server_WorkerTaskTrace(PRPC_ASYNC_STATE async,handle_t binding,HANDLE process,ULONG protocol,
    unsigned char application_version[32],DTASKMGR_KEY *key,ULONG *coverage,
    ULONG *count,WORKER_TRACE_NODE **entries)
{
    uint32_t actual=0,flags=0;
    DWORD pid,error;
    if(!coverage || !count || !entries)return reply(async,ERROR_INVALID_PARAMETER);
    *coverage=0;*count=0;*entries=NULL;
    if(!key)return reply(async,ERROR_INVALID_PARAMETER);
    error=identify(binding,process,protocol,application_version,&pid);
    if(!error)error=OpenNtBaseServiceTaskTrace(service,key,&flags,entries,&actual);
    if(!error){*coverage=flags;*count=actual;}
    return reply(async,error);
}
error_status_t Server_ObserveNativeCreationAsync(PRPC_ASYNC_STATE async,handle_t binding,HANDLE reporter,
    ULONG protocol,unsigned char application_version[32],HANDLE child,ULONG flags,hyper *node)
{
    if(!node)return reply(async,ERROR_INVALID_PARAMETER);
    *node=0;
    DWORD pid,error=identify(binding,reporter,protocol,application_version,&pid);
    uint64_t identity=0;
    if(!error)error=OpenNtBaseServiceObserveNativeCreation(service,reporter,child,flags,&identity);
    if(!error)*node=(hyper)identity;
    return reply(async,error);
}
error_status_t Server_ObserveDosEventAsync(PARTICIPANT,ULONG protocol,
    unsigned char application_version[32],const common_dos_observation *fact,ULONG gap)
{
    DWORD pid,result;
    result=identify(binding,process,protocol,application_version,&pid);
    if(!result && (!fact || gap>1))result=ERROR_INVALID_PARAMETER;
    if(!result)result=OpenNtBaseServiceObserveDosEvent(connection,pid,generation,fact,gap!=0);
    return reply(async,result);
}
error_status_t Server_CloseManagementNode(PRPC_ASYNC_STATE async,handle_t binding,HANDLE process,ULONG protocol,
    unsigned char application_version[32],DTASKMGR_KEY *key)
{
    if(!key)return reply(async,ERROR_INVALID_PARAMETER);
    DWORD pid,error=identify(binding,process,protocol,application_version,&pid);
    if(error)return reply(async,error);
    error=OpenNtBaseServiceCloseManagementNode(service,key);
    check_empty(FALSE);
    return reply(async,error);
}
error_status_t Server_BindWowTask(PARTICIPANT,ULONG task,USHORT htask,hyper *identity)
{
    *identity=0;
    REQUEST(BindWowTask,task,htask,(uint64_t *)identity);
}
error_status_t Server_RetireWowTask(PARTICIPANT,hyper identity)
{
    REQUEST(RetireWowTask,(uint64_t)identity);
}
error_status_t Server_TakeWowTaskClose(PARTICIPANT,hyper *identity)
{
    *identity=0;
    REQUEST(TakeWowTaskClose,(uint64_t *)identity);
}
error_status_t Server_FailWowTaskClose(PARTICIPANT,hyper identity)
{
    REQUEST(FailWowTaskClose,(uint64_t)identity);
}
error_status_t Server_ReportConsoleMembers(PARTICIPANT,ULONG count,ULONG *members)
{
    REQUEST(ReportConsoleMembers,count,members);
}
error_status_t Server_GetNextNativeCommand(handle_t binding,VDM_CONNECTION connection,HANDLE process,
    ULONG generation,VDM_NATIVE *start,HANDLE *caller_process,HANDLE *execution,HANDLE *frontend,ULONG *request,ULONG *caller_generation)
{
    DWORD pid,error;
    ZeroMemory(start,sizeof(*start));*caller_process=NULL;*execution=NULL;*frontend=NULL;*request=0;*caller_generation=0;
    error=broker_rpc_peer_process(&scope,binding,process,&pid);
    return error ? error : OpenNtBaseServiceGetNextNativeCommand(connection,pid,generation,
        start,caller_process,execution,frontend,request,caller_generation);
}
error_status_t Server_NativeStartupResult(PARTICIPANT,ULONG caller_generation,ULONG request,ULONG status,HANDLE target,HANDLE receipt)
{
    REQUEST(NativeStartupResult,
        caller_generation,request,status,target,receipt);
}
error_status_t Server_WorkerFrontendCapability(PARTICIPANT,HANDLE *capability)
{
    *capability=NULL;
    REQUEST(WorkerFrontendCapability,capability);
}
error_status_t Server_AcquireConsoleContext(PARTICIPANT,HANDLE frontend,HANDLE *capability)
{
    *capability=NULL;
    REQUEST(AcquireConsoleContext,
        frontend,capability);
}
error_status_t Server_RegisterNativeBackend(PARTICIPANT,HANDLE frontend)
{
    DWORD pid,error=broker_rpc_peer_process(&scope,binding,process,&pid);
    if(!error && !frontend)error=ERROR_INVALID_PARAMETER;
    if(!error)error=OpenNtBaseServiceRegisterNativeBackend(connection,pid,generation,frontend);
    return reply(async,error);
}
error_status_t Server_RequestParticipantExit(PARTICIPANT,ULONG exit_scope)
{
    REQUEST(RequestParticipantExit,exit_scope);
}
error_status_t Server_WorkerIoCheckpoint(PARTICIPANT,ULONG reason,ULONG request,ULONG *decision)
{
    *decision=WORKER_IO_KEEP;
    REQUEST(WorkerIoCheckpoint,reason,request,decision);
}
error_status_t Server_WorkerIoTransition(PARTICIPANT,ULONG action)
{
    REQUEST(WorkerIoTransition,action);
}
error_status_t Server_OpenNativeBackend(PARTICIPANT,HANDLE *release)
{
    DWORD pid,error=broker_rpc_peer_process(&scope,binding,process,&pid);
    *release=NULL;
    if(!error)error=OpenNtBaseServiceRegisterNativeBackend(connection,pid,generation,NULL);
    if(!error)error=OpenNtBaseServiceWorkerIoReleaseEvent(connection,pid,generation,release);
    return reply(async,error);
}
error_status_t Server_CompleteWorkerChannel(PARTICIPANT,ULONG request,ULONG exit_code,ULONG io_error,ULONG io_flags)
{
    REQUEST(CompleteNativeRequest,request,exit_code,io_error,io_flags);
}
error_status_t Server_BindNativeTarget(PARTICIPANT,ULONG request,HANDLE target,HANDLE receipt)
{
    REQUEST(BindNativeTarget,request,target,receipt);
}
error_status_t Server_RegisterFrontendRoot(PARTICIPANT,HANDLE capability,common_frontend_key *key,HANDLE *changed)
{
    ZeroMemory(key,sizeof(*key));*changed=NULL;
    DWORD pid,error=broker_rpc_peer_process(&scope,binding,process,&pid);
    if(!error)error=OpenNtBaseServiceRegisterFrontendRoot(connection,pid,generation,capability,key,changed);
    return reply(async,error);
}
error_status_t Server_RegisterFrontendLease(PARTICIPANT,common_frontend_key key,LONGLONG console_window,ULONG creator_pid,ULONG borrowed,
    HANDLE restored)
{
    DWORD pid,error=broker_rpc_peer_process(&scope,binding,process,&pid);
    if(!error)error=OpenNtBaseServiceValidateNativeFrontend(connection,pid,generation,&key);
    if(!error)error=OpenNtBaseServiceRegisterFrontendLease(connection,pid,generation,
        (uint64_t)console_window,creator_pid,borrowed!=0,restored);
    return reply(async,error);
}
error_status_t Server_FrontendJoinCandidate(PARTICIPANT,common_frontend_key key,ULONG *nonce,ULONG *candidate_pid)
{
    DWORD pid,error=broker_rpc_peer_process(&scope,binding,process,&pid);
    *nonce=*candidate_pid=0;
    if(!error)error=OpenNtBaseServiceValidateNativeFrontend(connection,pid,generation,&key);
    if(!error)error=OpenNtBaseServiceFrontendJoinCandidate(connection,pid,generation,nonce,candidate_pid);
    return reply(async,error);
}
error_status_t Server_FrontendJoinDecision(PARTICIPANT,common_frontend_key key,ULONG nonce,ULONG same_console)
{
    DWORD pid,error=broker_rpc_peer_process(&scope,binding,process,&pid);
    if(!error)error=OpenNtBaseServiceValidateNativeFrontend(connection,pid,generation,&key);
    if(!error)error=OpenNtBaseServiceFrontendJoinDecision(connection,pid,generation,nonce,same_console!=0);
    return reply(async,error);
}
error_status_t Server_FrontendNotice(PARTICIPANT,common_frontend_key key,ULONG action)
{
    DWORD pid,error=broker_rpc_peer_process(&scope,binding,process,&pid);
    if(!error && (action==FE_NOTICE_READY || action==FE_NOTICE_RESTORED || action==FE_NOTICE_QUIESCED))
        error=OpenNtBaseServiceValidateNativeFrontend(connection,pid,generation,&key);
    if(!error)switch(action) {
    case FE_NOTICE_READY: error=OpenNtBaseServiceFrontendLeaseReady(connection,pid,generation);break;
    case FE_NOTICE_RESTORED: error=OpenNtBaseServiceFrontendConsoleRestored(connection,pid,generation);break;
    case FE_NOTICE_QUIESCED: error=OpenNtBaseServiceFrontendCloseQuiesced(connection,pid,generation);break;
    case FE_NOTICE_DETACHED: error=OpenNtBaseServiceFrontendIoDisconnectedInstance(connection,pid,generation,&key);break;
    case FE_NOTICE_CLOSE: error=OpenNtBaseServiceCloseFrontendInstance(connection,pid,generation,&key);break;
    case FE_NOTICE_UNREGISTER: error=OpenNtBaseServiceUnregisterFrontendInstance(connection,pid,generation,&key);break;
    default: error=ERROR_INVALID_PARAMETER;
    }
    return reply(async,error);
}
error_status_t Server_JoinFrontend(PARTICIPANT,HANDLE capability,HANDLE execution,HANDLE *root,ULONG *root_generation)
{
    *root=NULL;*root_generation=0;
    REQUEST(JoinFrontend,capability,execution,root,root_generation);
}
error_status_t Server_RetireWorkerlessFrontend(PARTICIPANT,common_frontend_key key,ULONG *retired)
{
    if(!retired)return reply(async,ERROR_INVALID_PARAMETER);
    *retired=0;
    REQUEST(RetireFrontendInstance,&key,retired);
}
error_status_t Server_RequestFrontend(PARTICIPANT,HANDLE capability)
{
    REQUEST(RequestFrontend,capability);
}
error_status_t Server_FrontendRequest(PARTICIPANT,common_frontend_key key,ULONG *request,HANDLE *worker)
{
    *request=0;*worker=NULL;
    REQUEST(FrontendRequestInstance,&key,request,worker);
}
error_status_t Server_AttachFrontendRequest(PARTICIPANT,common_frontend_key key,ULONG request,HANDLE channel,HANDLE ready)
{
    REQUEST(AttachFrontendRequestInstance,&key,request,channel,ready);
}
error_status_t Server_WaitFrontend(PARTICIPANT,HANDLE *pipe,HANDLE *frontend,ULONG *frontend_generation,HANDLE *ready)
{
    *pipe=NULL;*frontend=NULL;*frontend_generation=0;*ready=NULL;
    REQUEST(WaitFrontend,
        pipe,frontend,frontend_generation,ready);
}
error_status_t Server_First(PARTICIPANT,ULONG *first)
{
    *first=0;
    REQUEST(First,first);
}
error_status_t Server_RegisterWowExec(PARTICIPANT,ULONG window)
{
    REQUEST(RegisterWowExec,window);
}
error_status_t Server_WowStarted(PARTICIPANT,ULONG task)
{
    REQUEST(WowStarted,task);
}
error_status_t Server_WowStartup(PARTICIPANT,ULONG parent_receipt,HANDLE *event,ULONG *started)
{
    DWORD pid;
    BOOL value=FALSE;
    RPC_STATUS status;
    *event=NULL; *started=0;
    status=broker_rpc_peer_process(&scope,binding,process,&pid);
    if (status) return reply(async,status);
    /* Service returns an owned wait-only duplicate; RPC consumes that copy. */
    status=OpenNtBaseServiceWowStartup(connection,pid,generation,parent_receipt,event,&value);
    if (!status) *started=value ? 1u : 0u;
    return reply(async,status);
}
error_status_t Server_Check(PARTICIPANT,VDM_CHECK *input,ULONG nf,HANDLE *files,ULONG np,HANDLE *pipes,
    HANDLE *parentEvent,ULONG *parentReceipt,VDM_CHECK_RESULT *output)
{
    DWORD pid,error;
    uint32_t parent_receipt=0;
    HANDLE parent_event=NULL;
    *parentEvent=NULL;*parentReceipt=0;ZeroMemory(output,sizeof(*output));
    error=broker_rpc_peer_process(&scope,binding,process,&pid);
    if (error) return reply(async,error);
    HANDLE streams[3]={0};
    ULONG used=0;
    for(unsigned i=0;i<3;i++) {
        ULONG slot=input->streams[i];
        if(!slot)continue;
        if(slot<=nf)streams[i]=files[slot-1];
        else if(slot>3 && slot<=3+np)streams[i]=pipes[slot-4];
        else return reply(async,ERROR_INVALID_PARAMETER);
        used|=1u<<(slot-1);
    }
    if(used!=((1u<<nf)-1 | ((1u<<np)-1)<<3))
        return reply(async,ERROR_INVALID_PARAMETER);
    error=OpenNtBaseServiceCheck(connection,pid,generation,input,streams,output,
        &parent_event,&parent_receipt);
    if(!error && parent_event)
        error=win32_handle_duplicate(GetCurrentProcess(),parent_event,GetCurrentProcess(),parentEvent);
    if (!error) *parentReceipt=(ULONG)parent_receipt;
    return reply(async,error);
}
error_status_t Server_Get(PARTICIPANT,VDM_GET *input,HANDLE *wait,HANDLE pipes[3],HANDLE files[3],VDM_GET_RESULT *output)
{
    DWORD pid,error;
    ULONG count=0;
    HANDLE event=NULL,standard[3]={0};
    *wait=NULL;
    ZeroMemory(output,sizeof(*output));
    ZeroMemory(pipes,3*sizeof(HANDLE));
    ZeroMemory(files,3*sizeof(HANDLE));
    error=broker_rpc_peer_process(&scope,binding,process,&pid);
    if(!error)error=OpenNtBaseServiceGet(connection,pid,generation,input,output,&event,standard,&count);
    if(error)return reply(async,error);

    /* RPC consumes output handles. The event stays with BaseSrv. Get
     * transfers each distinct stream once, so duplicate only aliases. */
    if(event)error=win32_handle_duplicate(GetCurrentProcess(),event,GetCurrentProcess(),wait);
    for(ULONG i=0;i<count;i++) {
        HANDLE h=standard[i];
        if(!h)continue;
        HANDLE *slot=GetFileType(h)==FILE_TYPE_PIPE ? &pipes[i] : &files[i];
        ULONG j=0;
        while(j<i && standard[j]!=h)++j;
        if(j==i)*slot=h;
        else if(!error)error=win32_handle_duplicate(GetCurrentProcess(),h,GetCurrentProcess(),slot);
    }
    if(error) {
        OpenNtBaseReleaseGetCommand(output);
        if(*wait)CloseHandle(*wait);
        *wait=NULL;
        for(ULONG i=0;i<count;i++) {
            if(pipes[i])CloseHandle(pipes[i]);
            if(files[i])CloseHandle(files[i]);
            pipes[i]=files[i]=NULL;
        }
    }
    return reply(async,error);
}
error_status_t Server_Exit(PARTICIPANT,ULONG isWow,ULONG wowTask,ULONG *closeWorkerWait)
{
    if(!closeWorkerWait || isWow>1)return reply(async,ERROR_INVALID_PARAMETER);
    *closeWorkerWait=0;
    REQUIRE_PEER();
    BOOL close=FALSE;
    error=OpenNtBaseServiceExit(connection,pid,generation,(BOOL)isWow,wowTask,&close);
    if(!error)*closeWorkerWait=close!=FALSE;
    return reply(async,error);
}
error_status_t Server_ExitCode(PARTICIPANT,ULONG parentReceipt,ULONG *exitCode)
{
    if(!exitCode || !parentReceipt)return reply(async,ERROR_INVALID_PARAMETER);
    *exitCode=0;
    REQUEST(ExitCode,parentReceipt,exitCode);
}
error_status_t Server_Reenter(PARTICIPANT,ULONG increment)
{
    REQUEST(Reenter,increment);
}
error_status_t Server_Disconnect(PRPC_ASYNC_STATE async,handle_t binding,HANDLE process,ULONG generation,VDM_CONNECTION *connection)
{
    DWORD pid,result=broker_rpc_peer_process(&scope,binding,process,&pid);
    if (!result && !OpenNtBaseServicePeer(*connection,pid,generation)) result=ERROR_ACCESS_DENIED;
    if (!result) result=OpenNtBaseServiceDisconnect(*connection);
    if (!result) *connection=NULL;
    if (!result) check_empty(FALSE);
    return reply(async,result);
}
error_status_t Server_RegisterEmbeddedFrontend(PARTICIPANT,LONGLONG vm,LONGLONG incarnation,common_frontend_key *key,
    HANDLE *notification,HANDLE *changed)
{
    common_frontend_location location={(uint64_t)vm,(uint64_t)incarnation};
    DWORD pid,error;
    ZeroMemory(key,sizeof(*key));*changed=NULL;*notification=NULL;
    error=broker_rpc_peer_process(&scope,binding,process,&pid);
    if(!error)error=OpenNtBaseServiceRegisterEmbeddedFrontend(connection,pid,generation,
        &location,key,notification,changed);
    return reply(async,error);
}
