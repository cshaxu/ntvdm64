#include "service.h"
#include <stdio.h>
#include "ntsrv-exe/service/base_service.h"
#include "ntsrv-exe/transport/rpc_security.h"
#include "ntsrv-exe/idle_policy.h"
#include "common/protocol/version_interface.h"
#include "lib-win32/handle/duplicate_interface.h"

static ntsrv_exe_base_service *ntsrv_exe_service;
static common_base_srv_broker_rpc_scope ntsrv_exe_rpc_scope;
static const byte ntsrv_exe_version[APP_VERSION_BYTES]=APP_VERSION;
static SRWLOCK ntsrv_exe_idle_lock=SRWLOCK_INIT;
static ntsrv_exe_basesrv_idle_policy ntsrv_exe_idle;
static HANDLE ntsrv_exe_changed;

static RPC_STATUS RPC_ENTRY ntsrv_exe_authorize(RPC_IF_HANDLE interface_id,void *binding)
{
    (void)interface_id;
    return ntsrv_exe_broker_rpc_authorize(&ntsrv_exe_rpc_scope,binding);
}

static void WINAPI ntsrv_exe_signal_change(void *event)
{
    SetEvent(event);
}

/* Only an authenticated Connect competes with expiry. Never take idle_lock
 * in the service's notification callback, which may run under its lock. */
static DWORD ntsrv_exe_serve(void)
{
    HANDLE events[]={ntsrv_exe_changed,ntsrv_exe_base_service_frontend_lifetime_changed(ntsrv_exe_service)};
    for(;;){
        DWORD error=ntsrv_exe_base_service_reconcile_frontends(ntsrv_exe_service);
        if(error)return error;
        AcquireSRWLockExclusive(&ntsrv_exe_idle_lock);
        BOOL empty=ntsrv_exe_base_service_is_empty(ntsrv_exe_service);
        ULONGLONG now=GetTickCount64();
        ntsrv_exe_basesrv_idle_arm(&ntsrv_exe_idle,now,empty);
        int action=ntsrv_exe_basesrv_idle_expire(&ntsrv_exe_idle,now,empty);
        DWORD timeout=action==NTSRV_EXE_BASESRV_IDLE_REARM ? (DWORD)(ntsrv_exe_idle.deadline-now) : INFINITE;
        ReleaseSRWLockExclusive(&ntsrv_exe_idle_lock);
        if(action==NTSRV_EXE_BASESRV_IDLE_STOP)return 0;
        if(WaitForMultipleObjects(ARRAYSIZE(events),events,FALSE,timeout)==WAIT_FAILED)
            return GetLastError();
    }
}

int main(int argc,char **argv)
{
    RPC_IF_HANDLE api=Server_vdm_service_v83_0_s_ifspec;
    if(argc!=2 || !common_base_srv_broker_parse_startup_id(argv[1]))return ERROR_INVALID_PARAMETER;
    if(!common_base_srv_broker_rpc_capture_scope(&ntsrv_exe_rpc_scope))return GetLastError();
    DWORD error=RpcServerUseProtseqEpW((RPC_WSTR)L"ncalrpc",RPC_C_PROTSEQ_MAX_REQS_DEFAULT,
        (RPC_WSTR)ntsrv_exe_rpc_scope.endpoint,NULL);
    if(error)return error;
    ntsrv_exe_changed=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!ntsrv_exe_changed)return GetLastError();
    ntsrv_exe_service=ntsrv_exe_base_service_start();
    if(!ntsrv_exe_service || !ntsrv_exe_base_service_configure_empty_notify(ntsrv_exe_service,ntsrv_exe_signal_change,ntsrv_exe_changed))
        return ERROR_INVALID_STATE;
    error=RpcServerRegisterAuthInfoW(NULL,RPC_C_AUTHN_WINNT,NULL,NULL);
    if(!error)error=RpcServerRegisterIfEx(api,NULL,NULL,
        RPC_IF_ALLOW_LOCAL_ONLY|RPC_IF_ALLOW_SECURE_ONLY,RPC_C_LISTEN_MAX_CALLS_DEFAULT,ntsrv_exe_authorize);
    if(!error){
        error=RpcServerListen(1,RPC_C_LISTEN_MAX_CALLS_DEFAULT,TRUE);
        if(!error){
            puts("basesrv: listening");
            fflush(stdout);
            error=ntsrv_exe_serve();
            RpcMgmtStopServerListening(NULL);
            RpcMgmtWaitServerListen();
        }
        RpcServerUnregisterIf(api,NULL,TRUE);
    }
    if(!ntsrv_exe_base_service_stop(ntsrv_exe_service))return error ? error : ERROR_BUSY;
    CloseHandle(ntsrv_exe_changed);
    return error;
}

static error_status_t ntsrv_exe_finish(PRPC_ASYNC_STATE call,DWORD result)
{
    return RpcAsyncCompleteCall(call,&result);
}

#define NTSRV_EXE_RPC_CALL PRPC_ASYNC_STATE call,handle_t binding
#define NTSRV_EXE_VERSION DWORD protocol,byte application_version[32]
#define NTSRV_EXE_VISITOR NTSRV_EXE_RPC_CALL,HANDLE process,NTSRV_EXE_VERSION
#define NTSRV_EXE_PEER_ARGS handle_t binding,VDM_CONNECTION connection,HANDLE process,DWORD generation
#define NTSRV_EXE_PEER PRPC_ASYNC_STATE call,NTSRV_EXE_PEER_ARGS
#define NTSRV_EXE_ROOT NTSRV_EXE_PEER,common_frontend_key key

static DWORD ntsrv_exe_verify_version(NTSRV_EXE_VERSION)
{
    return protocol==APP_PROTOCOL_VERSION && !memcmp(application_version,ntsrv_exe_version,sizeof(ntsrv_exe_version))
        ? 0 : ERROR_REVISION_MISMATCH;
}
static DWORD ntsrv_exe_visitor(handle_t binding,HANDLE process,NTSRV_EXE_VERSION,DWORD *pid)
{
    DWORD error=ntsrv_exe_broker_rpc_peer_process(&ntsrv_exe_rpc_scope,binding,process,pid);
    return error ? error : ntsrv_exe_verify_version(protocol,application_version);
}
#define NTSRV_EXE_VISIT ntsrv_exe_visitor(binding,process,protocol,application_version,&pid)

error_status_t Server_Connect(NTSRV_EXE_VISITOR,DWORD *server_protocol,byte server_version[32],
    VDM_CONNECTION *connection,DWORD *generation,HANDLE *server,HANDLE *shutdown,
    HANDLE *console_close,HANDLE *wow_task_close)
{
    DWORD pid,error=NTSRV_EXE_VISIT;
    *server_protocol=APP_PROTOCOL_VERSION;
    memcpy(server_version,ntsrv_exe_version,sizeof(ntsrv_exe_version));
    *generation=0;
    *connection=NULL;
    *server=*shutdown=*console_close=*wow_task_close=NULL;
    if(error)return ntsrv_exe_finish(call,error);
    AcquireSRWLockExclusive(&ntsrv_exe_idle_lock);
    error=ntsrv_exe_basesrv_idle_connect(&ntsrv_exe_idle);
    ReleaseSRWLockExclusive(&ntsrv_exe_idle_lock);
    if(error)return ntsrv_exe_finish(call,error);
    ntsrv_exe_base_connection *peer=NULL;
    DWORD ticket=0;
    *server=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,GetCurrentProcessId());
    if(!*server)error=GetLastError();
    if(!error)error=ntsrv_exe_base_service_connect(ntsrv_exe_service,process,&peer,&ticket);
    if(!error)error=ntsrv_exe_base_service_connection_controls(peer,pid,ticket,shutdown,console_close,wow_task_close);
    if(error){
        if(peer)ntsrv_exe_base_service_disconnect(peer);
        if(*server)CloseHandle(*server);
        *server=NULL;
    }else{
        *connection=peer;
        *generation=ticket;
    }
    AcquireSRWLockExclusive(&ntsrv_exe_idle_lock);
    --ntsrv_exe_idle.pending;
    ReleaseSRWLockExclusive(&ntsrv_exe_idle_lock);
    SetEvent(ntsrv_exe_changed);
    return ntsrv_exe_finish(call,error);
}

void __RPC_USER VDM_CONNECTION_rundown(VDM_CONNECTION connection)
{
    ntsrv_exe_base_service_disconnect(connection);
    SetEvent(ntsrv_exe_changed);
}

static DWORD ntsrv_exe_authenticate(NTSRV_EXE_PEER_ARGS,DWORD *pid)
{
    DWORD error=ntsrv_exe_broker_rpc_peer_process(&ntsrv_exe_rpc_scope,binding,process,pid);
    if(error)return error;
    return ntsrv_exe_base_service_peer(connection,*pid,generation) ? 0 : ERROR_ACCESS_DENIED;
}

error_status_t Server_Disconnect(NTSRV_EXE_RPC_CALL,HANDLE process,DWORD generation,VDM_CONNECTION *connection)
{
    DWORD pid,error=ntsrv_exe_authenticate(binding,*connection,process,generation,&pid);
    if(!error){
        error=ntsrv_exe_base_service_disconnect(*connection);
        *connection=NULL;
        SetEvent(ntsrv_exe_changed);
    }
    return ntsrv_exe_finish(call,error);
}

#define NTSRV_EXE_AUTH DWORD pid,error=ntsrv_exe_authenticate(binding,connection,process,generation,&pid)
#define NTSRV_EXE_OWNER connection,pid,generation
#define NTSRV_EXE_FORWARD(method,...) do { \
    NTSRV_EXE_AUTH; \
    if(!error)error=method(NTSRV_EXE_OWNER,__VA_ARGS__); \
    return ntsrv_exe_finish(call,error); \
} while(0)

error_status_t Server_RequestParticipantExit(NTSRV_EXE_PEER,DWORD action)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_request_participant_exit,action); }
error_status_t Server_StartFrontend(NTSRV_EXE_PEER,hyper window,DWORD borrowed,HANDLE *root,HANDLE *cap,HANDLE *restored)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_start_frontend,window,borrowed,root,cap,restored); }
error_status_t Server_JoinFrontend(NTSRV_EXE_PEER,HANDLE frontend,HANDLE execution,HANDLE *root,DWORD *ticket)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_join_frontend,frontend,execution,root,ticket); }
error_status_t Server_AcquireConsoleContext(NTSRV_EXE_PEER,HANDLE frontend,HANDLE *cap)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_acquire_console_context,frontend,cap); }
error_status_t Server_FrontendStartupResult(NTSRV_EXE_PEER,HANDLE cap,DWORD status)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_frontend_startup_result,cap,status); }
error_status_t Server_WaitFrontendConsoleRestored(NTSRV_EXE_PEER)
{
    NTSRV_EXE_AUTH;
    return ntsrv_exe_finish(call,error ? error : ntsrv_exe_base_service_wait_frontend_console_restored(NTSRV_EXE_OWNER));
}
error_status_t Server_ReportConsoleMembers(NTSRV_EXE_PEER,DWORD count,DWORD *ids)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_report_console_members,count,ids); }
error_status_t Server_WorkerFrontendCapability(NTSRV_EXE_PEER,HANDLE *cap)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_worker_frontend_capability,cap); }
error_status_t Server_RequestFrontend(NTSRV_EXE_PEER,HANDLE cap)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_request_frontend,cap); }
error_status_t Server_RegisterFrontendRoot(NTSRV_EXE_PEER,HANDLE cap,common_frontend_key *key,HANDLE *event)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_register_frontend_root,cap,key,event); }
error_status_t Server_RegisterEmbeddedFrontend(NTSRV_EXE_PEER,hyper vm,hyper incarnation,
    common_frontend_key *key,HANDLE *notification,HANDLE *event)
{
    common_protocol_frontend_location location={vm,incarnation};
    NTSRV_EXE_FORWARD(ntsrv_exe_base_service_register_embedded_frontend,&location,key,notification,event);
}

#define NTSRV_EXE_NATIVE_ROOT NTSRV_EXE_AUTH; if(!error)error=ntsrv_exe_base_service_validate_native_frontend(NTSRV_EXE_OWNER,&key)
error_status_t Server_RegisterFrontendLease(NTSRV_EXE_ROOT,hyper window,DWORD creator,DWORD borrowed,HANDLE restored)
{
    NTSRV_EXE_NATIVE_ROOT;
    if(!error)error=ntsrv_exe_base_service_register_frontend_lease(NTSRV_EXE_OWNER,window,creator,borrowed,restored);
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_FrontendJoinCandidate(NTSRV_EXE_ROOT,DWORD *nonce,DWORD *candidate)
{
    NTSRV_EXE_NATIVE_ROOT;
    if(!error)error=ntsrv_exe_base_service_frontend_join_candidate(NTSRV_EXE_OWNER,nonce,candidate);
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_FrontendJoinDecision(NTSRV_EXE_ROOT,DWORD nonce,DWORD same)
{
    NTSRV_EXE_NATIVE_ROOT;
    if(!error)error=ntsrv_exe_base_service_frontend_join_decision(NTSRV_EXE_OWNER,nonce,same);
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_FrontendNotice(NTSRV_EXE_ROOT,DWORD action)
{
    NTSRV_EXE_AUTH;
    if(!error && (action==COMMON_PROTOCOL_FE_NOTICE_QUIESCED || action==COMMON_PROTOCOL_FE_NOTICE_RESTORED || action==COMMON_PROTOCOL_FE_NOTICE_READY))
        error=ntsrv_exe_base_service_validate_native_frontend(NTSRV_EXE_OWNER,&key);
    if(!error)switch(action){
    case COMMON_PROTOCOL_FE_NOTICE_DETACHED:error=ntsrv_exe_base_service_frontend_io_disconnected_instance(NTSRV_EXE_OWNER,&key);break;
    case COMMON_PROTOCOL_FE_NOTICE_CLOSE:error=ntsrv_exe_base_service_close_frontend_instance(NTSRV_EXE_OWNER,&key);break;
    case COMMON_PROTOCOL_FE_NOTICE_UNREGISTER:error=ntsrv_exe_base_service_unregister_frontend_instance(NTSRV_EXE_OWNER,&key);break;
    case COMMON_PROTOCOL_FE_NOTICE_QUIESCED:error=ntsrv_exe_base_service_frontend_close_quiesced(NTSRV_EXE_OWNER);break;
    case COMMON_PROTOCOL_FE_NOTICE_RESTORED:error=ntsrv_exe_base_service_frontend_console_restored(NTSRV_EXE_OWNER);break;
    case COMMON_PROTOCOL_FE_NOTICE_READY:error=ntsrv_exe_base_service_frontend_lease_ready(NTSRV_EXE_OWNER);break;
    default:error=ERROR_INVALID_PARAMETER;
    }
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_RetireWorkerlessFrontend(NTSRV_EXE_ROOT,DWORD *retired)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_retire_frontend_instance,&key,retired); }
error_status_t Server_FrontendRequest(NTSRV_EXE_ROOT,DWORD *request,HANDLE *worker)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_frontend_request_instance,&key,request,worker); }
error_status_t Server_AttachFrontendRequest(NTSRV_EXE_ROOT,DWORD request,HANDLE channel,HANDLE ready)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_attach_frontend_request_instance,&key,request,channel,ready); }
error_status_t Server_WaitFrontend(NTSRV_EXE_PEER,HANDLE *channel,HANDLE *frontend,DWORD *ticket,HANDLE *ready)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_wait_frontend,channel,frontend,ticket,ready); }
error_status_t Server_WorkerIoCheckpoint(NTSRV_EXE_PEER,DWORD reason,DWORD request,DWORD *decision)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_worker_io_checkpoint,reason,request,decision); }
error_status_t Server_WorkerIoTransition(NTSRV_EXE_PEER,DWORD action)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_worker_io_transition,action); }

error_status_t Server_StartNativeWorker(NTSRV_EXE_PEER,DWORD type,HANDLE *worker)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_start_native_worker,type,worker); }
error_status_t Server_OpenNativeBackend(NTSRV_EXE_PEER,HANDLE *release)
{
    NTSRV_EXE_AUTH;
    if(!error)error=ntsrv_exe_base_service_register_native_backend(NTSRV_EXE_OWNER,NULL);
    if(!error)error=ntsrv_exe_base_service_worker_io_release_event(NTSRV_EXE_OWNER,release);
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_RegisterNativeBackend(NTSRV_EXE_PEER,HANDLE frontend)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_register_native_backend,frontend); }
error_status_t Server_SubmitNativeRequest(NTSRV_EXE_PEER,DWORD operation,HANDLE frontend,
    VDM_NATIVE *start,HANDLE *target,HANDLE *receipt,DWORD *request)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_submit_native_request,operation,frontend,start,target,receipt,request); }
error_status_t Server_GetNextNativeCommand(NTSRV_EXE_PEER_ARGS,VDM_NATIVE *start,HANDLE *caller,
    HANDLE *execution,HANDLE *frontend,DWORD *request,DWORD *ticket)
{
    NTSRV_EXE_AUTH;
    return error ? error : ntsrv_exe_base_service_get_next_native_command(NTSRV_EXE_OWNER,start,caller,
        execution,frontend,request,ticket);
}
error_status_t Server_BindNativeTarget(NTSRV_EXE_PEER,DWORD request,HANDLE target,HANDLE receipt)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_bind_native_target,request,target,receipt); }
error_status_t Server_NativeStartupResult(NTSRV_EXE_PEER,DWORD ticket,DWORD request,DWORD status,
    HANDLE target,HANDLE receipt)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_native_startup_result,ticket,request,status,target,receipt); }
error_status_t Server_CompleteWorkerChannel(NTSRV_EXE_PEER,DWORD request,DWORD code,DWORD io_error,DWORD flags)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_complete_native_request,request,code,io_error,flags); }
error_status_t Server_FinishNativeRequest(NTSRV_EXE_PEER,DWORD request,DWORD *code,DWORD *completed)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_finish_native_request,request,code,completed); }

error_status_t Server_First(NTSRV_EXE_PEER,DWORD *first)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_first,first); }
static DWORD ntsrv_exe_copy_attachment(HANDLE source,HANDLE *out)
{
    HANDLE self=GetCurrentProcess();
    *out=NULL;
    return source ? lib_win32_handle_duplicate(self,source,self,out) : 0;
}
error_status_t Server_Check(NTSRV_EXE_PEER,VDM_CHECK *input,DWORD nf,HANDLE *files,DWORD np,HANDLE *pipes,
    HANDLE *parent,DWORD *receipt,VDM_CHECK_RESULT *output)
{
    NTSRV_EXE_AUTH;
    HANDLE streams[3]={0},event=NULL;
    uint32_t token=0;
    for(unsigned i=0;!error && i<3;i++){
        DWORD slot=input->streams[i];
        if(!slot)continue;
        if(slot<=nf && files)streams[i]=files[slot-1];
        else if(slot>3 && slot<=3+np && pipes)streams[i]=pipes[slot-4];
        if(!streams[i])error=ERROR_INVALID_HANDLE;
    }
    if(!error)error=ntsrv_exe_base_service_check(NTSRV_EXE_OWNER,input,streams,output,&event,&token);
    if(!error)error=ntsrv_exe_copy_attachment(event,parent);
    *receipt=error ? 0 : token;
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_StartVdmWorker(NTSRV_EXE_PEER,DWORD chars,WCHAR *environment,DWORD show,
    HANDLE frontend,HANDLE *worker,HANDLE *parent,DWORD *receipt)
{
    NTSRV_EXE_AUTH;
    *worker=*parent=NULL;
    *receipt=0;
    if(!error)error=ntsrv_exe_base_service_start_vdm_worker(NTSRV_EXE_OWNER,chars,environment,show,frontend,worker,parent,receipt);
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_Get(NTSRV_EXE_PEER,VDM_GET *input,HANDLE *wait,HANDLE *pipes,HANDLE *files,
    VDM_GET_RESULT *output)
{
    DWORD pid,error=ntsrv_exe_broker_rpc_peer_process(&ntsrv_exe_rpc_scope,binding,process,&pid),count=0;
    HANDLE streams[3]={0},borrowed=NULL;
    *wait=NULL;
    ZeroMemory(output,sizeof(*output));
    if(!error)error=ntsrv_exe_base_service_get(NTSRV_EXE_OWNER,input,output,&borrowed,streams,&count);
    if(!error)error=ntsrv_exe_copy_attachment(borrowed,wait);
    /* Each RPC slot consumes its own reference, even when several streams
     * shared a single receipt. Keep only first occurrences on failure. */
    for(unsigned i=0;i<3;i++){
        pipes[i]=files[i]=NULL;
        for(unsigned j=0;j<i && streams[i];j++)if(streams[j]==streams[i]){
            streams[i]=NULL;
            if(!error)error=ntsrv_exe_copy_attachment(streams[j],&streams[i]);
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
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_Exit(NTSRV_EXE_PEER,DWORD wow,DWORD task,DWORD *close_wait)
{
    NTSRV_EXE_AUTH;
    BOOL close=FALSE;
    if(!error)error=ntsrv_exe_base_service_exit(NTSRV_EXE_OWNER,wow,task,&close);
    *close_wait=close;
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_ExitCode(NTSRV_EXE_PEER,DWORD receipt,DWORD *code)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_exit_code,receipt,code); }
error_status_t Server_Reenter(NTSRV_EXE_PEER,DWORD increment)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_reenter,increment); }
error_status_t Server_RegisterWowExec(NTSRV_EXE_PEER,DWORD window)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_register_wow_exec,window); }
error_status_t Server_WowStarted(NTSRV_EXE_PEER,DWORD task)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_wow_started,task); }
error_status_t Server_WowStartup(NTSRV_EXE_PEER,DWORD receipt,HANDLE *event,DWORD *started)
{
    NTSRV_EXE_AUTH;
    BOOL ready=FALSE;
    *event=NULL;
    if(!error)error=ntsrv_exe_base_service_wow_startup(NTSRV_EXE_OWNER,receipt,event,&ready);
    *started=ready;
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_BindWowTask(NTSRV_EXE_PEER,DWORD task,USHORT htask,hyper *identity)
{
    NTSRV_EXE_AUTH;
    uint64_t id=0;
    if(!error)error=ntsrv_exe_base_service_bind_wow_task(NTSRV_EXE_OWNER,task,htask,&id);
    *identity=id;
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_RetireWowTask(NTSRV_EXE_PEER,hyper identity)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_retire_wow_task,identity); }
error_status_t Server_TakeWowTaskClose(NTSRV_EXE_PEER,hyper *identity)
{
    NTSRV_EXE_AUTH;
    uint64_t id=0;
    if(!error)error=ntsrv_exe_base_service_take_wow_task_close(NTSRV_EXE_OWNER,&id);
    *identity=id;
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_FailWowTaskClose(NTSRV_EXE_PEER,hyper identity)
{ NTSRV_EXE_FORWARD(ntsrv_exe_base_service_fail_wow_task_close,identity); }

error_status_t Server_ObserveDosEventAsync(NTSRV_EXE_PEER,NTSRV_EXE_VERSION,const common_dos_observation *fact,DWORD gap)
{
    NTSRV_EXE_AUTH;
    if(!error)error=ntsrv_exe_verify_version(protocol,application_version);
    if(!error)error=ntsrv_exe_base_service_observe_dos_event(NTSRV_EXE_OWNER,fact,gap);
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_ObserveNativeCreationAsync(NTSRV_EXE_VISITOR,HANDLE child,DWORD flags)
{
    DWORD pid,error=NTSRV_EXE_VISIT;
    if(!error)error=ntsrv_exe_base_service_observe_native_creation(ntsrv_exe_service,process,child,flags);
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_TaskSnapshot(NTSRV_EXE_VISITOR,DWORD *count,DTASKMGR_WORKER **entries)
{
    DWORD pid,error=NTSRV_EXE_VISIT;
    uint32_t n=0;
    uint64_t epoch;
    *entries=NULL;
    if(!error)error=ntsrv_exe_base_service_snapshot_copy(ntsrv_exe_service,&epoch,entries,&n);
    *count=n;
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_WorkerTaskTrace(NTSRV_EXE_VISITOR,DTASKMGR_KEY *key,DWORD *coverage,
    DWORD *count,WORKER_TRACE_NODE **entries)
{
    DWORD pid,error=NTSRV_EXE_VISIT;
    uint32_t flags=0,n=0;
    *entries=NULL;
    if(!error)error=ntsrv_exe_base_service_task_trace(ntsrv_exe_service,key,&flags,entries,&n);
    *coverage=flags;
    *count=n;
    return ntsrv_exe_finish(call,error);
}
error_status_t Server_CloseManagementNode(NTSRV_EXE_VISITOR,DTASKMGR_KEY *key)
{
    DWORD pid,error=NTSRV_EXE_VISIT;
    if(!error)error=ntsrv_exe_base_service_close_management_node(ntsrv_exe_service,key);
    return ntsrv_exe_finish(call,error);
}
