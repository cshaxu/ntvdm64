/* Process lifecycle. Only broker instructions grant retirement. */
#include "worker_lifecycle.h"
#include "ntvdm-exe/command/include/command_launch.h"
#include "compat/command/command_process_interface.h"
#include "compat/include/mvdm_softpc_event_thread.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "common/base-srv/base_rpc_client_interface.h"
#include "common/protocol/frontend_lifecycle_interface.h"
#include "worker-base/input_watch_interface.h"

extern BOOL CntrlHandler(ULONG);
extern void TerminateVDM(void);
extern UINT VdmExitCode;
extern HANDLE hWOWDll;
static struct {
    session *owner;
    worker_base_input_watch *watch;
    HANDLE stop,fault,task;
    volatile LONG exit_owner;
    INIT_ONCE group;
    DWORD reply;
    BOOL active;
} lifecycle;

static LONG claim(void){return InterlockedCompareExchange(&lifecycle.exit_owner,GetCurrentThreadId(),0);}
static DWORD WINAPI handle_close(void *owner)
{
    InterlockedExchange(&lifecycle.exit_owner,GetCurrentThreadId());
    if(!session_thread_bind(owner))return ERROR_INVALID_STATE;
    CntrlHandler(CTRL_CLOSE_EVENT);
    session_thread_unbind(owner);
    return 0;
}
/* Both the watcher and a naturally returning CPU can observe console death.
 * The original control handler needs its own binding and a bounded join. */
static void dispatch_close(void *owner)
{
    HANDLE h=CreateThread(NULL,0,handle_close,owner,0,NULL);
    if(h){
        WaitForSingleObject(h,COMMON_PROTOCOL_LIFECYCLE_GRACE_MS);
        CloseHandle(h);
    }
    TerminateProcess(GetCurrentProcess(),(UINT)CONTROL_C_EXIT);
}
static void console_instruction(void *s){if(!claim())dispatch_close(s);}
static void finish(void *s,DWORD code)
{
    if(claim())return;
    if(code==ERROR_INVALID_HANDLE)VdmExitCode=code;
    if(session_thread_bind(s)){
        TerminateVDM();
        session_thread_unbind(s);
    }
    TerminateProcess(GetCurrentProcess(),code);
}
static void worker_instruction(void *s){finish(s,ERROR_CANCELLED);}
static void service_lost(void *s){finish(s,ERROR_INVALID_HANDLE);}

DWORD ntvdm_worker_lifecycle_fault_event(HANDLE *out)
{
    if(!out)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    if(!lifecycle.fault)return ERROR_INVALID_STATE;
    HANDLE process=GetCurrentProcess();
    return DuplicateHandle(process,lifecycle.fault,process,out,EVENT_MODIFY_STATE,FALSE,0)?0:GetLastError();
}
static DWORD fault(void *s)
{
    (void)s;
    if(!lifecycle.exit_owner)common_base_srv_client_request_participant_exit();
    return 0;
}
static DWORD close_task(void *s)
{
    typedef DWORD (WINAPI *terminate_fn)(uint64_t);
    uint64_t ticket=0;
    (void)s;
    DWORD rc=common_base_srv_client_take_wow_task_close(&ticket);
    if(rc)return rc==ERROR_NOT_FOUND ? 0 : rc;
    terminate_fn close=hWOWDll && ticket ? (terminate_fn)GetProcAddress(hWOWDll,"W32TerminateTaskTicket") : NULL;
    return close && !close(ticket) ? 0 : OpenNtBaseClientFailWowTaskClose(ticket);
}
static DWORD wow(ULONG id,USHORT task,BOOL bind)
{
    uint64_t ticket;
    if(!bind)return OpenNtBaseClientWowStarted(id);
    return OpenNtBaseClientBindWowTask(id,task,&ticket);
}
static BOOL CALLBACK request(PINIT_ONCE once,void *arg,void **out)
{
    (void)once;(void)arg;(void)out;
    lifecycle.reply=common_base_srv_client_request_console_exit();
    return TRUE;
}
static DWORD console_exit(void)
{
    if(!lifecycle.active || !compat_worker_input_terminal_events.console_close)return ERROR_INVALID_STATE;
    if(!InitOnceExecuteOnce(&lifecycle.group,request,NULL,NULL))return GetLastError();
    return lifecycle.reply;
}
static DWORD authorize(DWORD code)
{
    LONG previous=claim();
    if(previous && previous!=(LONG)GetCurrentThreadId())Sleep(INFINITE);
    if(!previous){
        DWORD signal=compat_worker_wait_terminal(0);
        if(signal==WAIT_TIMEOUT){
            common_base_srv_client_request_participant_exit();
            signal=compat_worker_wait_terminal(INFINITE);
        }
        if(signal==WAIT_OBJECT_0+2 && lifecycle.active)dispatch_close(lifecycle.owner);
        if(signal==WAIT_FAILED || signal==WAIT_OBJECT_0)return VdmExitCode=ERROR_INVALID_HANDLE;
    }
    return common_base_srv_client_failure(0)==ERROR_INVALID_HANDLE ? ERROR_INVALID_HANDLE : code;
}
DWORD ntvdm_worker_lifecycle_exit_result(DWORD code)
{
    ntvdm_worker_lifecycle_authorize_exit();
    return common_base_srv_client_failure(0)==ERROR_INVALID_HANDLE ? ERROR_INVALID_HANDLE : code;
}
DWORD ntvdm_worker_lifecycle_begin(session *s,BOOL text)
{
    static const compat_worker_hooks hooks={console_exit,authorize,wow};
    if(!s || lifecycle.owner)return ERROR_INVALID_STATE;
    compat_worker_terminal_events *e=&compat_worker_input_terminal_events;
    DWORD err=common_base_srv_client_worker_controls(&e->server,&e->worker_close,&e->console_close,&lifecycle.task);
    if(err)return err;
    lifecycle.owner=s;
    if(!text)e->console_close=NULL;
    lifecycle.stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!lifecycle.stop)return GetLastError();
    if(text && !(lifecycle.fault=CreateEventW(NULL,TRUE,FALSE,NULL)))return GetLastError();
    compat_command_bind_start(ntvdm_command_start_original,s);
    compat_worker_bind_control(&hooks);
    return 0;
}
DWORD ntvdm_worker_lifecycle_activate(void)
{
    compat_worker_terminal_events *e=&compat_worker_input_terminal_events;
    if(!lifecycle.owner)return 0;
    if(lifecycle.active || !lifecycle.stop)return ERROR_INVALID_STATE;
    lifecycle.active=TRUE;
    lifecycle.watch=worker_base_input_watch_create(e->console_close,e->worker_close,lifecycle.task,
        lifecycle.stop,fault,console_instruction,worker_instruction,close_task,NULL,lifecycle.owner);
    if(!lifecycle.watch)return GetLastError();
    DWORD rc=lifecycle.fault ? worker_base_input_watch_bind(lifecycle.watch,lifecycle.fault) : 0;
    return rc ? rc : common_base_srv_client_watch_broker(service_lost,lifecycle.owner);
}
void NtvdmActivateLifecycle(void)
{
    DWORD rc=ntvdm_worker_lifecycle_activate();
    if(!rc)return;
    VdmExitCode=ntvdm_worker_lifecycle_exit_result(rc);
    TerminateVDM();
}
void ntvdm_worker_lifecycle_end(void)
{
    compat_command_bind_start(NULL,NULL);
    compat_worker_bind_control(NULL);
    common_base_srv_client_stop_broker_watch();
    worker_base_input_watch_destroy(lifecycle.watch);
    if(lifecycle.fault)CloseHandle(lifecycle.fault);
    if(lifecycle.stop)CloseHandle(lifecycle.stop);
    compat_worker_exit_rundown=NULL;
    ZeroMemory(&compat_worker_input_terminal_events,sizeof compat_worker_input_terminal_events);
    ZeroMemory(&lifecycle,sizeof lifecycle);
}
