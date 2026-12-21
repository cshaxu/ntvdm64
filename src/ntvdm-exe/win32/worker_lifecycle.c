/* Process lifecycle is independent of the optional character frontend. */
#include "worker_lifecycle.h"
#include "compat/include/command_process.h"
#include "ntvdm-exe/command/include/command_launch.h"
#include "compat/include/mvdm_softpc_event_thread.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "worker-base/connection.h"
#include "worker-base/input_watch.h"
#include "common/protocol/frontend_lifecycle.h"
#include "common/base_srv/base_rpc_client.h"
#include "ntvdm-exe/softpc/include/mvdm_standalone_worker.h"

extern BOOL CntrlHandler(ULONG type);
extern VOID TerminateVDM(VOID);
extern UINT VdmExitCode;
extern HANDLE hWOWDll;
static struct {
    session *owner;
    volatile LONG exit_owner;
    BOOL original_ready;
    INIT_ONCE group;
    DWORD group_result;
    HANDLE stop,task_close,fault;
    HANDLE console_request,console_completion;
    worker_base_input_watch *watch;
    PTP_WAIT exit_wait;
} lifecycle;

DWORD ntvdm_worker_lifecycle_fault_event(HANDLE *event)
{
    if(!event)return ERROR_INVALID_PARAMETER;
    *event=NULL;
    if(!lifecycle.fault)return ERROR_INVALID_STATE;
    return DuplicateHandle(GetCurrentProcess(),lifecycle.fault,GetCurrentProcess(),
        event,EVENT_MODIFY_STATE,FALSE,0) ? ERROR_SUCCESS : GetLastError();
}
static DWORD report_io_fault(void *context)
{
    (void)context;
    if(!InterlockedCompareExchange(&lifecycle.exit_owner,0,0))
        (void)OpenNtBaseClientRequestParticipantExit();
    /* Do not acknowledge/rearm this local fault. The watcher still receives
     * service close instructions; submission never grants local teardown. */
    return ERROR_SUCCESS;
}

static DWORD WINAPI close_console(void *context)
{
    session *owner=context;
    /* The grace helper may run on a new thread. Transfer the already claimed
     * cleanup right to that thread before it enters any original cleanup. */
    InterlockedExchange(&lifecycle.exit_owner,(LONG)GetCurrentThreadId());
    if(!session_thread_bind(owner))return ERROR_INVALID_STATE;
    (void)CntrlHandler(CTRL_CLOSE_EVENT);
    (void)session_thread_unbind(owner);
    return ERROR_SUCCESS;
}
static DWORD WINAPI close_worker(void *context)
{
    session *owner=context;
    InterlockedExchange(&lifecycle.exit_owner,(LONG)GetCurrentThreadId());
    if(!session_thread_bind(owner))return ERROR_INVALID_STATE;
    /* Original TerminateVDM selects DOS or whole-WOW cleanup itself. */
    TerminateVDM();
    (void)session_thread_unbind(owner);
    return ERROR_PROCESS_ABORTED;
}
static void console_instruction(void *context)
{
    if(InterlockedCompareExchange(&lifecycle.exit_owner,(LONG)GetCurrentThreadId(),0))return;
    worker_base_shutdown_close(close_console,context,
        OPENNT_LIFECYCLE_GRACE_MS,CONTROL_C_EXIT,NULL);
}
static void worker_instruction(void *context)
{
    if(InterlockedCompareExchange(&lifecycle.exit_owner,(LONG)GetCurrentThreadId(),0))return;
    worker_base_shutdown_close(close_worker,context,INFINITE,ERROR_CANCELLED,NULL);
}
static DWORD task_instruction(void *context)
{
    typedef DWORD (WINAPI *terminate_ticket_fn)(uint64_t);
    terminate_ticket_fn terminate_ticket;
    uint64_t identity=0;DWORD error;
    (void)context;
    error=OpenNtBaseClientTakeWowTaskClose(&identity);
    if(error==ERROR_NOT_FOUND)return ERROR_SUCCESS; /* stale source record retired normally */
    if(error)return error;
    if(!identity || !hWOWDll)error=ERROR_INVALID_STATE;
    else {
        terminate_ticket=(terminate_ticket_fn)GetProcAddress(hWOWDll,"W32TerminateTaskTicket");
        error=terminate_ticket ? terminate_ticket(identity) : ERROR_PROC_NOT_FOUND;
    }
    if(!error)return ERROR_SUCCESS;
    /* Injection was not accepted locally. Release this request for a later
     * authenticated management action; do not spin or kill the whole worker. */
    return OpenNtBaseClientFailWowTaskClose(identity);
}
static void service_lost(void *context)
{
    if(InterlockedCompareExchange(&lifecycle.exit_owner,(LONG)GetCurrentThreadId(),0))return;
    /* Original DOS/WOW termination owns guest and host cleanup. RPC failure
     * is already latched, so ExitVDM cannot wait on the dead service. */
    VdmExitCode=ERROR_INVALID_HANDLE;
    worker_base_shutdown_close(close_worker,context,INFINITE,ERROR_INVALID_HANDLE,NULL);
}
static void CALLBACK console_cleanup_request(PTP_CALLBACK_INSTANCE instance,
    void *context, PTP_WAIT wait, TP_WAIT_RESULT result)
{
    (void)wait;
    (void)result;
    (void)CallbackMayRunLong(instance);
    /* Acknowledge before cleanup; the original caller then parks until exit.
     * This is the sole control operation requiring a different thread. */
    SetEvent(lifecycle.console_completion);
    worker_base_shutdown_close(close_console,context,
        OPENNT_LIFECYCLE_GRACE_MS,CONTROL_C_EXIT,NULL);
}

static BOOL CALLBACK request_group(PINIT_ONCE once,void *arg,void **ctx)
{
    (void)once;(void)arg;(void)ctx;
    lifecycle.group_result=OpenNtBaseClientRequestConsoleExit();
    return TRUE;
}
static DWORD request_close(void)
{
    if(!lifecycle.original_ready || !mvdm_softpc_input_terminal_events.console_close)
        return ERROR_INVALID_STATE;
    return InitOnceExecuteOnce(&lifecycle.group,request_group,NULL,NULL)
        ? lifecycle.group_result : GetLastError();
}
static DWORD report_wow_startup(ULONG request,USHORT task,BOOL bind)
{
    uint64_t ticket;
    return bind ? OpenNtBaseClientBindWowTask(request,task,&ticket)
                : OpenNtBaseClientWowStarted(request);
}
static DWORD authorize_exit(DWORD status)
{
    LONG tid=(LONG)GetCurrentThreadId();
    LONG prior=InterlockedCompareExchange(&lifecycle.exit_owner,tid,0);
    if(prior && prior!=tid)Sleep(INFINITE);
    if(!prior){
        DWORD instruction=mvdm_softpc_wait_terminal(0);
        if(instruction==WAIT_TIMEOUT){
            OpenNtBaseClientRequestParticipantExit();
            instruction=mvdm_softpc_wait_terminal(INFINITE);
        }
        if(instruction==WAIT_OBJECT_0+2 && lifecycle.original_ready &&
           SetEvent(lifecycle.console_request) &&
           WaitForSingleObject(lifecycle.console_completion,INFINITE)==WAIT_OBJECT_0)
            Sleep(INFINITE);
        if(instruction==WAIT_OBJECT_0 || instruction==WAIT_FAILED){
            VdmExitCode=ERROR_INVALID_HANDLE;
            return ERROR_INVALID_HANDLE;
        }
    }
    return OpenNtBaseClientFailure(0)==ERROR_INVALID_HANDLE ? ERROR_INVALID_HANDLE : status;
}
static const mvdm_worker_hooks worker_control={
    request_close,authorize_exit,mvdm_standalone_worker_close_frontends,report_wow_startup
};

void ntvdm_worker_lifecycle_end(void)
{
    compat_command_bind_start(NULL, NULL);
    mvdm_softpc_bind_control(NULL);
    if (lifecycle.exit_wait) {
        SetThreadpoolWait(lifecycle.exit_wait, NULL, NULL);
        WaitForThreadpoolWaitCallbacks(lifecycle.exit_wait, TRUE);
        CloseThreadpoolWait(lifecycle.exit_wait);
    }
    if (lifecycle.console_request) CloseHandle(lifecycle.console_request);
    if (lifecycle.console_completion) CloseHandle(lifecycle.console_completion);
    OpenNtBaseClientStopBrokerWatch();
    if(lifecycle.stop)SetEvent(lifecycle.stop);
    worker_base_input_watch_destroy(lifecycle.watch);
    if(lifecycle.stop)CloseHandle(lifecycle.stop);
    if(lifecycle.fault)CloseHandle(lifecycle.fault);
    /* The connection owns all three lifecycle handles. */
    ZeroMemory(&mvdm_softpc_input_terminal_events,sizeof(mvdm_softpc_input_terminal_events));
    mvdm_softpc_exit_rundown = NULL;
    ZeroMemory(&lifecycle,sizeof(lifecycle));
}
DWORD ntvdm_worker_lifecycle_exit_result(DWORD exit_code)
{
    ntvdm_worker_lifecycle_authorize_exit();
    return OpenNtBaseClientFailure(0)==ERROR_INVALID_HANDLE ? ERROR_INVALID_HANDLE : exit_code;
}
DWORD ntvdm_worker_lifecycle_begin(session *owner,BOOL character_io)
{
    DWORD error;
    mvdm_softpc_terminal_events events;
    if(!owner || lifecycle.owner || lifecycle.exit_wait)return ERROR_INVALID_STATE;
    if (character_io) {
        lifecycle.console_request = CreateEventW(NULL, FALSE, FALSE, NULL);
        if (!lifecycle.console_request) return GetLastError();
        lifecycle.console_completion = CreateEventW(NULL, FALSE, FALSE, NULL);
        if (!lifecycle.console_completion) return GetLastError();
        lifecycle.exit_wait = CreateThreadpoolWait(console_cleanup_request, owner, NULL);
        if (!lifecycle.exit_wait) return GetLastError();
        SetThreadpoolWait(lifecycle.exit_wait, lifecycle.console_request, NULL);
    }
    error=OpenNtBaseClientWorkerControls(&events.server,&events.worker_close,&events.console_close,&lifecycle.task_close);
    if(error)return error;
    if(!character_io)events.console_close=NULL;
    lifecycle.owner=owner;
    mvdm_softpc_input_terminal_events=events;
    lifecycle.stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!lifecycle.stop)return GetLastError();
    /* WOW has no Console-close membership. No frontend is created or queried. */
    if(character_io) {
        lifecycle.fault=CreateEventW(NULL,TRUE,FALSE,NULL);
        if(!lifecycle.fault)return GetLastError();
    }
    compat_command_bind_start(ntvdm_command_start_original, owner);
    InitOnceInitialize(&lifecycle.group);
    mvdm_softpc_bind_control(&worker_control);
    return ERROR_SUCCESS;
}
DWORD ntvdm_worker_lifecycle_activate(void)
{
    DWORD error;
    if(!lifecycle.owner)return ERROR_SUCCESS; /* Non-standalone fixtures. */
    if(lifecycle.original_ready || !lifecycle.stop)return ERROR_INVALID_STATE;
    lifecycle.original_ready=TRUE;
    lifecycle.watch=worker_base_input_watch_create(mvdm_softpc_input_terminal_events.console_close,
        mvdm_softpc_input_terminal_events.worker_close,lifecycle.task_close,lifecycle.stop,report_io_fault,console_instruction,
        worker_instruction,task_instruction,NULL,lifecycle.owner);
    if(!lifecycle.watch)return GetLastError();
    if(lifecycle.fault) {
        error=worker_base_input_watch_bind(lifecycle.watch,lifecycle.fault);
        if(error)return error;
    }
    return OpenNtBaseClientWatchBroker(service_lost,lifecycle.owner);
}
void NtvdmActivateLifecycle(void)
{
    DWORD error=ntvdm_worker_lifecycle_activate();
    if(error) {
        VdmExitCode=ntvdm_worker_lifecycle_exit_result(error);
        TerminateVDM();
    }
}
