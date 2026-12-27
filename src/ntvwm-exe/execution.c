#include "execution.h"
#include "native_process.h"
#include "console_state.h"
#include "common/base-srv/base_rpc_client_interface.h"
#include "common/base-srv/scope_interface.h"
#include "common/native-hook/installer_interface.h"
#include "common/protocol/frontend_protocol_interface.h"
#include "lib-win32/process-launch/child_interface.h"

typedef struct {
    ntvwm_exe_executions *group;
    ntvwm_exe_next_command command;
    DWORD binding;
} ntvwm_exe_job_t;

static DWORD ntvwm_exe_create_target(ntvwm_exe_next_command *c,HANDLE receipt,HANDLE *target)
{
    PROCESS_INFORMATION pi={0};
    DWORD status=ntvwm_exe_native_launch_start_suspended(&c->start,c->sender,c->frontend,c->execution,&pi);
    if(status)return status;
    common_native_hook_context policy;
    status=common_native_hook_context_paths(&policy);
    if(!status){
        policy.run16_id=common_base_srv_broker_run16_id;
        policy.frontend=c->frontend;
        policy.execution=c->execution;
        status=common_native_hook_install(pi.hProcess,&policy,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT);
    }
    if(!status)status=common_base_srv_client_bind_native_target(c->request,pi.hProcess,receipt);
    status=lib_win32_process_launch_commit(&pi,status,TRUE);
    if(!status){
        CloseHandle(pi.hThread);
        *target=pi.hProcess;
    }
    return status;
}

static DWORD ntvwm_exe_wait_target(ntvwm_exe_executions *g,HANDLE target,DWORD *code)
{
    HANDLE waits[]={target,g->stop};
    DWORD signaled=WaitForMultipleObjects(2,waits,FALSE,INFINITE);
    if(signaled!=WAIT_OBJECT_0)return signaled==WAIT_FAILED ? GetLastError() : ERROR_PROCESS_ABORTED;
    return GetExitCodeProcess(target,code) ? 0 : GetLastError();
}

static DWORD ntvwm_exe_execute(ntvwm_exe_next_command *c,ntvwm_exe_executions *g,DWORD status)
{
    DWORD id=c->request;
    HANDLE receipt=NULL,target=NULL;
    BOOL acquired=FALSE;
    if(!status && !id)status=g ? ntvwm_exe_resume_io(g->carrier,g->stop) : ERROR_INVALID_DATA;
    if(!status && id){
        status=common_codec_native_launch_validate(&c->start);
        if(!status && !(receipt=CreateEventW(NULL,TRUE,FALSE,NULL)))status=GetLastError();
        if(!status && g){
            status=ntvwm_exe_begin_io(g->carrier,g->stop);
            acquired=!status;
        }
        if(!status)status=ntvwm_exe_create_target(c,receipt,&target);
        if(acquired)ntvwm_exe_release_launch(g->carrier);
    }
    DWORD caller=c->caller_generation,rpc=0,code=0;
    ntvwm_exe_dispose_next_command(c);
    if(target)rpc=common_base_srv_client_native_startup_result(caller,id,status,target,receipt);
    if(receipt)CloseHandle(receipt);
    if(acquired && target && !rpc)rpc=ntvwm_exe_wait_target(g,target,&code);

    /* Rejected launches have no receipt. Drain any acquired route before
     * waking the caller and serialize the checkpoint through completion. */
    if(acquired)AcquireSRWLockExclusive(&g->completion);
    BOOL occupied=FALSE;
    BOOL empty=acquired && target && !rpc && ntvwm_exe_console_quiescent(GetProcessId(target),&occupied);
    DWORD io=acquired ? ntvwm_exe_end_io(g->carrier,id,occupied) : 0;
    if(!target){
        rpc=common_base_srv_client_native_startup_result(caller,id,status,NULL,NULL);
        DWORD cleanup=ntvwm_exe_complete_next_command(id,0);
        if(!rpc)rpc=cleanup ? cleanup : io;
    }else if(acquired && !rpc){
        DWORD flags=empty ? COMMON_PROTOCOL_NATIVE_COMPLETION_CONSOLE_EMPTY : 0;
        rpc=common_base_srv_client_complete_native_request(id,code,io,flags);
    }
    if(acquired)ReleaseSRWLockExclusive(&g->completion);
    if(target)CloseHandle(target);
    return rpc;
}

DWORD ntvwm_exe_launch_gui(ntvwm_exe_next_command *c)
{
    return ntvwm_exe_execute(c,NULL,c->frontend || !c->request ? ERROR_INVALID_DATA : 0);
}

static void ntvwm_exe_finish_request(ntvwm_exe_executions *g)
{
    EnterCriticalSection(&g->lock);
    if(--g->active==0 && !SetEvent(g->idle))RaiseFailFastException(NULL,NULL,0);
    LeaveCriticalSection(&g->lock);
}

static DWORD WINAPI ntvwm_exe_run_job(void *arg)
{
    ntvwm_exe_job_t *job=arg;
    ntvwm_exe_executions *g=job->group;
    DWORD error=ntvwm_exe_execute(&job->command,g,job->binding);
    HeapFree(GetProcessHeap(),0,job);
    if(error && !InterlockedCompareExchange(&g->failure,error,0))ntvwm_exe_worker_fault(g->carrier,error);
    ntvwm_exe_finish_request(g);
    return error;
}

DWORD ntvwm_exe_executions_open(ntvwm_exe_executions *g,ntvwm_exe_carrier_t *carrier)
{
    *g=(ntvwm_exe_executions){.carrier=carrier};
    g->stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!g->stop)return GetLastError();
    g->idle=CreateEventW(NULL,TRUE,TRUE,NULL);
    if(!g->idle){
        DWORD error=GetLastError();
        CloseHandle(g->stop);
        return error;
    }
    InitializeCriticalSection(&g->lock);
    return 0;
}

DWORD ntvwm_exe_execution_start(ntvwm_exe_executions *g,ntvwm_exe_next_command *c,DWORD binding)
{
    if(!g || !c)return ERROR_INVALID_PARAMETER;
    ntvwm_exe_job_t *job=HeapAlloc(GetProcessHeap(),0,sizeof(*job));
    if(!job)return ERROR_NOT_ENOUGH_MEMORY;
    *job=(ntvwm_exe_job_t){g,*c,binding};
    EnterCriticalSection(&g->lock);
    if(!g->active++)ResetEvent(g->idle);
    LeaveCriticalSection(&g->lock);
    HANDLE thread=CreateThread(NULL,0,ntvwm_exe_run_job,job,0,NULL);
    if(!thread){
        DWORD error=GetLastError();
        HeapFree(GetProcessHeap(),0,job);
        ntvwm_exe_finish_request(g);
        return error;
    }
    CloseHandle(thread);
    *c=(ntvwm_exe_next_command){0};
    return 0;
}

DWORD ntvwm_exe_executions_wait_idle(ntvwm_exe_executions *g)
{
    if(WaitForSingleObject(g->idle,INFINITE)!=WAIT_OBJECT_0)return GetLastError();
    return InterlockedCompareExchange(&g->failure,0,0);
}

void ntvwm_exe_executions_close(ntvwm_exe_executions *g)
{
    if(!SetEvent(g->stop) || WaitForSingleObject(g->idle,INFINITE)!=WAIT_OBJECT_0)
        RaiseFailFastException(NULL,NULL,0);
    /* The last finisher sets idle immediately before leaving this section. */
    EnterCriticalSection(&g->lock);
    LeaveCriticalSection(&g->lock);
    DeleteCriticalSection(&g->lock);
    CloseHandle(g->idle);
    CloseHandle(g->stop);
}
