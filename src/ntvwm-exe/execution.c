/* Recovered from NTCON native_console_request.c. NTVWM creates the native
 * target on its own Console; the requester receives that actual process. */
#include "common/base_srv/scope.h"
#include "execution.h"
#include "common/base_srv/base_rpc_client.h"
#include "console_state.h"
#include "ntvwm-exe/native_process.h"
#include "common/protocol/frontend_protocol.h"
#include "worker-base/connection.h"
#include "common/native-hook/installer.h"
struct ntvwm_executions {
    CRITICAL_SECTION lock;
    HANDLE stop,idle,broker_failed;
    DWORD active,broker_error;
    ntvwm_execution_io io;
    ntvwm_execution_fault fault;
    void *fault_context;
};
typedef struct ntvwm_execution {
    ntvwm_executions *owner;
    HANDLE root_capability,sender,execution;
    VDM_NATIVE start;
    DWORD request,preflight_error,caller_generation;
} ntvwm_execution;
static void release_request(ntvwm_execution *request)
{
    native_launch_free(&request->start);
    if(request->sender)CloseHandle(request->sender);
    if(request->execution)CloseHandle(request->execution);
    if(request->root_capability)CloseHandle(request->root_capability);
    HeapFree(GetProcessHeap(),0,request);
}
static void finish_request(ntvwm_executions *owner)
{
    EnterCriticalSection(&owner->lock);
    if(!--owner->active && !SetEvent(owner->idle))
        RaiseFailFastException(NULL,NULL,0); /* Cannot confirm the drain. */
    LeaveCriticalSection(&owner->lock);
}
void ntvwm_executions_note_broker_failure(ntvwm_executions *owner,DWORD error)
{
    ntvwm_execution_fault fault;
    void *context;
    if(!owner || !error)return;
    EnterCriticalSection(&owner->lock);
    if(!owner->broker_error)owner->broker_error=error;
    fault=owner->fault;context=owner->fault_context;
    SetEvent(owner->broker_failed);
    LeaveCriticalSection(&owner->lock);
    if(fault)fault(context,error);
}
static DWORD launch_request(ntvwm_execution *request,HANDLE receipt,HANDLE *target)
{
    const VDM_NATIVE *header=&request->start;
    run16_native_start start={0};
    HANDLE local[3]={0};DWORD i,j,error=ERROR_SUCCESS;
    start.application=*header->fields[0].data ? header->fields[0].data : NULL;
    start.command=header->fields[1].data;
    start.directory=header->fields[2].data;start.environment=header->fields[3].data;
    start.console_mask=request->root_capability ? header->console_mask : 0;
    start.capabilities[0]=request->root_capability;start.capabilities[1]=request->execution;
    for(i=0;i<3;++i) {
        HANDLE source;
        if((uint64_t)header->standard[i]>(uint64_t)(ULONG_PTR)-1) { error=ERROR_INVALID_HANDLE;goto done; }
        source=(HANDLE)(ULONG_PTR)header->standard[i];
        if(header->console_mask&(1u<<i)) {
            /* GUI inherits redirected files/pipes but no text Console or
             * frontend capability from its launcher/worker. */
            start.standard[i]=NULL;continue;
        }
        if(!source || source==INVALID_HANDLE_VALUE) { start.standard[i]=source;continue; }
        for(j=0;j<i;++j)if(header->standard[j]==header->standard[i] && local[j])break;
        if(j<i)local[i]=local[j];
        else if(!DuplicateHandle(request->sender,source,GetCurrentProcess(),&local[i],
            0,FALSE,DUPLICATE_SAME_ACCESS)) { error=GetLastError();goto done; }
        if(GetFileType(local[i])!=FILE_TYPE_DISK && GetFileType(local[i])!=FILE_TYPE_PIPE &&
            GetFileType(local[i])!=FILE_TYPE_CHAR) {
            error=ERROR_INVALID_HANDLE;goto done;
        }
        start.standard[i]=local[i];
    }
    {
        PROCESS_INFORMATION process={0};
        error=ntvwm_native_launch_start_suspended(&start,header->fields[3].size,&process);
        if(!error) {
            nthook_context hook;
            error=nthook_context_paths(&hook);
            if(!error) {
                hook.run16_id=broker_run16_id;
                hook.frontend=start.capabilities[0];hook.execution=start.capabilities[1];
                error=nthook_install(process.hProcess,&hook,NATIVE_HOOK_INTERCEPT);
            }
        }
        /* Bind the direct target identity before it can execute.  S24 does
         * not assign a Job here: descendant observation is deferred and must
         * never decide direct-command admission or completion. */
        if(!error)error=OpenNtBaseClientBindNativeTarget(request->request,process.hProcess,receipt);
        if(!error && ResumeThread(process.hThread)==(DWORD)-1)error=GetLastError();
        if(!error) {
            if(process.hThread)CloseHandle(process.hThread);
            *target=process.hProcess;
        } else {
            /* The target has not been handed off until ResumeThread succeeds.
             * This is the one permitted startup rollback, never a tree kill. */
            (void)nthook_abort_child(&process,error);
        }
    }
done:
    for(i=0;i<3;++i)if(local[i]) {
        for(j=0;j<i;++j)if(local[j]==local[i])break;
        if(j==i)CloseHandle(local[i]);
    }
    return error;
}
static DWORD WINAPI serve(void *context)
{
    ntvwm_execution *request=context;
    ntvwm_executions *owner=request->owner;
    DWORD startup_status=ERROR_SUCCESS;
    HANDLE target=NULL,receipt=NULL;DWORD error=ERROR_SUCCESS;
    BOOL bound=FALSE,broker_completed=FALSE;
    if(!request->request) {
        startup_status=owner->io.begin ? owner->io.begin(owner->io.context,owner->stop) : ERROR_NOT_SUPPORTED;
        if(!startup_status) {
            if(owner->io.release_launch)owner->io.release_launch(owner->io.context);
            startup_status=owner->io.resume ? owner->io.resume(owner->io.context) : ERROR_NOT_SUPPORTED;
        }
        error=OpenNtBaseClientNativeStartupResult(request->caller_generation,request->request,
            startup_status,NULL,NULL);
        if(error)ntvwm_executions_note_broker_failure(owner,error);
        goto done;
    }
    if(native_launch_validate(&request->start)) {
        startup_status=ERROR_INVALID_DATA;
    } else if(request->preflight_error) {
        /* Publish validation failure before completing the broker record. */
        startup_status=request->preflight_error;
    } else {
        /* Prepare the completion object before target side effects.
         * Its typed binding is authenticated before ResumeThread. */
        receipt=CreateEventW(NULL,TRUE,FALSE,NULL);
        if(!receipt)startup_status=GetLastError();
        if(!startup_status) {
            startup_status=worker_base_start_character_io(request->root_capability!=NULL,
                owner->io.begin,owner->io.context,owner->stop);
            bound=request->root_capability!=NULL && !startup_status;
        }
        if(!startup_status)startup_status=launch_request(request,receipt,&target);
        if(bound && owner->io.release_launch)owner->io.release_launch(owner->io.context);
    }
    error=OpenNtBaseClientNativeStartupResult(request->caller_generation,request->request,
        startup_status,startup_status ? NULL : target,startup_status ? NULL : receipt);
    if(error)ntvwm_executions_note_broker_failure(owner,error);
    if(!error && !startup_status && !request->root_capability) {
        /* NTSRV retains only an observation reference and real exit watch.
         * The target remains owned by its normal Windows parent/lifetime;
         * startup releases this one-shot launcher request without local I/O. */
        broker_completed=TRUE;
        goto done;
    }
    if(!error && !startup_status){
        HANDLE waits[2]={target,owner->stop};
        if(WaitForMultipleObjects(2,waits,FALSE,INFINITE)==WAIT_OBJECT_0) {
            DWORD broker_error,exit_code=0,io_flags=0;
            if(!GetExitCodeProcess(target,&exit_code)) {
                error=GetLastError();
                ntvwm_executions_note_broker_failure(owner,error);
                goto done;
            }
            error=bound ? owner->io.end(owner->io.context,request->request) : ERROR_SUCCESS;
            bound=FALSE;
            /* One resource check after the direct process has exited. Do not
             * close an owned Console still used by an unregistered native
             * child. Failure is conservative; no timer or observed task is
             * introduced. The broker, not this worker, owns retirement. */
            if(ntvwm_console_quiescent(GetProcessId(target)))
                io_flags=NATIVE_COMPLETION_CONSOLE_EMPTY;
            /* Report only the real target's exit code after native I/O release.
             * NTSRV stores it and signals the launcher's direct receipt. */
            broker_error=OpenNtBaseClientCompleteNativeRequest(request->request,exit_code,error,io_flags);
            if(broker_error) {
                ntvwm_executions_note_broker_failure(owner,broker_error);
                error=broker_error;
                goto done;
            }
            broker_completed=TRUE;
        }
    }
done:
    if(bound)(void)owner->io.end(owner->io.context,request->request);
    if(receipt)CloseHandle(receipt);
    if(target)CloseHandle(target);
    if(!broker_completed){
        if(target) {
            /* A running target has not completed. Worker rundown, not a fake
             * success receipt, must fail the broker's outstanding record. */
            ntvwm_executions_note_broker_failure(owner,error ? error : ERROR_PROCESS_ABORTED);
        } else {
            DWORD completion_error=ntvwm_complete_next_command(request->request,0);
            if(completion_error)ntvwm_executions_note_broker_failure(owner,completion_error);
        }
    }
    release_request(request);
    finish_request(owner);
    return error;
}
DWORD ntvwm_executions_open(ntvwm_executions **output)
{
    ntvwm_executions *owner;DWORD error;
    if(!output)return ERROR_INVALID_PARAMETER;
    *output=NULL;
    owner=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*owner));
    if(!owner)return ERROR_NOT_ENOUGH_MEMORY;
    owner->stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    owner->idle=CreateEventW(NULL,TRUE,TRUE,NULL);
    owner->broker_failed=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!owner->stop || !owner->idle || !owner->broker_failed) {
        error=GetLastError();
        if(owner->stop)CloseHandle(owner->stop);
        if(owner->idle)CloseHandle(owner->idle);
        if(owner->broker_failed)CloseHandle(owner->broker_failed);
        HeapFree(GetProcessHeap(),0,owner);return error;
    }
    InitializeCriticalSection(&owner->lock);
    *output=owner;return ERROR_SUCCESS;
}
void ntvwm_executions_bind_io(ntvwm_executions *owner,const ntvwm_execution_io *io)
{ owner->io=*io; }
void ntvwm_executions_bind_fault(ntvwm_executions *owner,ntvwm_execution_fault fault,void *context)
{ owner->fault=fault;owner->fault_context=context; }
BOOL ntvwm_executions_idle(ntvwm_executions *owner)
{ return WaitForSingleObject(owner->idle,0)==WAIT_OBJECT_0; }
DWORD ntvwm_executions_wait_idle(ntvwm_executions *owner)
{
    DWORD wait,error;
    if(!owner)return ERROR_INVALID_PARAMETER;
    /* Test/shutdown drain, not the production admission gate: nested CMD
     * requires GetNext while an earlier direct target is still active.
     * A latched completion failure wins over idle for callers draining. */
    wait=WaitForSingleObject(owner->idle,INFINITE);
    if(wait==WAIT_OBJECT_0 && WaitForSingleObject(owner->broker_failed,0)==WAIT_OBJECT_0) {
        EnterCriticalSection(&owner->lock);error=owner->broker_error;LeaveCriticalSection(&owner->lock);
        return error ? error : ERROR_BROKEN_PIPE;
    }
    return wait==WAIT_OBJECT_0 ? ERROR_SUCCESS :
        wait==WAIT_FAILED ? GetLastError() : ERROR_OPERATION_ABORTED;
}
DWORD ntvwm_execution_start(ntvwm_executions *owner,ntvwm_next_command *command,DWORD preflight_error)
{
    ntvwm_execution *request;
    DWORD error;HANDLE thread;
    /* The caller retains the command and all attachments until thread creation succeeds. */
    if(!owner || !command)return ERROR_INVALID_PARAMETER;
    request=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*request));
    if(!request)return ERROR_NOT_ENOUGH_MEMORY;
    request->owner=owner;request->root_capability=command->frontend;
    request->start=command->start;request->sender=command->sender;
    request->execution=command->execution;request->request=command->request;
    request->caller_generation=command->caller_generation;
    request->preflight_error=preflight_error;
    EnterCriticalSection(&owner->lock);
    if(WaitForSingleObject(owner->stop,0)!=WAIT_TIMEOUT) {
        LeaveCriticalSection(&owner->lock);HeapFree(GetProcessHeap(),0,request);return ERROR_OPERATION_ABORTED;
    }
    if(!owner->active && !ResetEvent(owner->idle)) {
        error=GetLastError();LeaveCriticalSection(&owner->lock);
        HeapFree(GetProcessHeap(),0,request);return error;
    }
    ++owner->active;
    LeaveCriticalSection(&owner->lock);
    thread=CreateThread(NULL,0,serve,request,0,NULL);
    if(!thread) { error=GetLastError();HeapFree(GetProcessHeap(),0,request);finish_request(owner);return error; }
    /* Only the live serving thread owns these handles from this point. */
    ZeroMemory(command,sizeof(*command));
    CloseHandle(thread);return ERROR_SUCCESS;
}
void ntvwm_executions_close(ntvwm_executions *owner)
{
    BOOL stopped;
    if(!owner)return;
    EnterCriticalSection(&owner->lock);stopped=SetEvent(owner->stop);LeaveCriticalSection(&owner->lock);
    if(!stopped || WaitForSingleObject(owner->idle,INFINITE)!=WAIT_OBJECT_0)
        RaiseFailFastException(NULL,NULL,0); /* Serving threads still own this state. */
    /* Last cleanup signals idle under lock; do not destroy the lock until it
     * has finished touching the owner. No target process is terminated. */
    EnterCriticalSection(&owner->lock);LeaveCriticalSection(&owner->lock);
    DeleteCriticalSection(&owner->lock);
    CloseHandle(owner->broker_failed);CloseHandle(owner->idle);CloseHandle(owner->stop);
    HeapFree(GetProcessHeap(),0,owner);
}
