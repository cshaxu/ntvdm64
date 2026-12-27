/* Process lifecycle. Only broker instructions grant retirement. */
#include "worker_lifecycle.h"
#include "ntvdm-exe/command/command_launch.h"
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
    ntvdm_exe_session *owner;
    worker_base_input_watch *watch;
    HANDLE stop,fault,task;
    volatile LONG exit_owner;
    INIT_ONCE group;
    DWORD reply;
    BOOL active;
} ntvdm_exe_lifecycle;

static LONG ntvdm_exe_claim(void){return InterlockedCompareExchange(&ntvdm_exe_lifecycle.exit_owner,GetCurrentThreadId(),0);}
static DWORD WINAPI ntvdm_exe_handle_close(void *owner)
{
    InterlockedExchange(&ntvdm_exe_lifecycle.exit_owner,GetCurrentThreadId());
    if(!ntvdm_exe_session_thread_bind(owner))return ERROR_INVALID_STATE;
    CntrlHandler(CTRL_CLOSE_EVENT);
    session_thread_unbind(owner);
    return 0;
}
/* Both the watcher and a naturally returning CPU can observe console death.
 * The original control handler needs its own binding and a bounded join. */
static void ntvdm_exe_dispatch_close(void *owner)
{
    HANDLE h=CreateThread(NULL,0,ntvdm_exe_handle_close,owner,0,NULL);
    if(h){
        WaitForSingleObject(h,COMMON_PROTOCOL_LIFECYCLE_GRACE_MS);
        CloseHandle(h);
    }
    TerminateProcess(GetCurrentProcess(),(UINT)CONTROL_C_EXIT);
}
static void ntvdm_exe_console_instruction(void *s){if(!ntvdm_exe_claim())ntvdm_exe_dispatch_close(s);}
static void ntvdm_exe_finish(void *s,DWORD code)
{
    if(ntvdm_exe_claim())return;
    if(code==ERROR_INVALID_HANDLE)VdmExitCode=code;
    if(ntvdm_exe_session_thread_bind(s)){
        TerminateVDM();
        session_thread_unbind(s);
    }
    TerminateProcess(GetCurrentProcess(),code);
}
static void ntvdm_exe_worker_instruction(void *s){ntvdm_exe_finish(s,ERROR_CANCELLED);}
static void ntvdm_exe_service_lost(void *s){ntvdm_exe_finish(s,ERROR_INVALID_HANDLE);}

DWORD ntvdm_exe_worker_lifecycle_fault_event(HANDLE *out)
{
    if(!out)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    if(!ntvdm_exe_lifecycle.fault)return ERROR_INVALID_STATE;
    HANDLE process=GetCurrentProcess();
    return DuplicateHandle(process,ntvdm_exe_lifecycle.fault,process,out,EVENT_MODIFY_STATE,FALSE,0)?0:GetLastError();
}
static DWORD ntvdm_exe_fault(void *s)
{
    (void)s;
    if(!ntvdm_exe_lifecycle.exit_owner)common_base_srv_client_request_participant_exit();
    return 0;
}
static DWORD ntvdm_exe_close_task(void *s)
{
    typedef DWORD (WINAPI *ntvdm_exe_terminate_fn)(uint64_t);
    uint64_t ticket=0;
    (void)s;
    DWORD rc=common_base_srv_client_take_wow_task_close(&ticket);
    if(rc)return rc==ERROR_NOT_FOUND ? 0 : rc;
    ntvdm_exe_terminate_fn close=hWOWDll && ticket ? (ntvdm_exe_terminate_fn)GetProcAddress(hWOWDll,"W32TerminateTaskTicket") : NULL;
    return close && !close(ticket) ? 0 : common_base_srv_client_fail_wow_task_close(ticket);
}
static DWORD ntvdm_exe_wow(ULONG id,USHORT task,BOOL bind)
{
    uint64_t ticket;
    if(!bind)return common_base_srv_client_wow_started(id);
    return common_base_srv_client_bind_wow_task(id,task,&ticket);
}
static BOOL CALLBACK ntvdm_exe_request(PINIT_ONCE once,void *arg,void **out)
{
    (void)once;(void)arg;(void)out;
    ntvdm_exe_lifecycle.reply=common_base_srv_client_request_console_exit();
    return TRUE;
}
static DWORD ntvdm_exe_console_exit(void)
{
    if(!ntvdm_exe_lifecycle.active || !compat_worker_input_terminal_events.console_close)return ERROR_INVALID_STATE;
    if(!InitOnceExecuteOnce(&ntvdm_exe_lifecycle.group,ntvdm_exe_request,NULL,NULL))return GetLastError();
    return ntvdm_exe_lifecycle.reply;
}
static DWORD ntvdm_exe_authorize(DWORD code)
{
    LONG previous=ntvdm_exe_claim();
    if(previous && previous!=(LONG)GetCurrentThreadId())Sleep(INFINITE);
    if(!previous){
        DWORD signal=compat_worker_wait_terminal(0);
        if(signal==WAIT_TIMEOUT){
            common_base_srv_client_request_participant_exit();
            signal=compat_worker_wait_terminal(INFINITE);
        }
        if(signal==WAIT_OBJECT_0+2 && ntvdm_exe_lifecycle.active)ntvdm_exe_dispatch_close(ntvdm_exe_lifecycle.owner);
        if(signal==WAIT_FAILED || signal==WAIT_OBJECT_0)return VdmExitCode=ERROR_INVALID_HANDLE;
    }
    return common_base_srv_client_failure(0)==ERROR_INVALID_HANDLE ? ERROR_INVALID_HANDLE : code;
}
DWORD ntvdm_exe_worker_lifecycle_exit_result(DWORD code)
{
    ntvdm_worker_lifecycle_authorize_exit();
    return common_base_srv_client_failure(0)==ERROR_INVALID_HANDLE ? ERROR_INVALID_HANDLE : code;
}
DWORD ntvdm_exe_worker_lifecycle_begin(ntvdm_exe_session *s,BOOL text)
{
    static const compat_worker_hooks hooks={ntvdm_exe_console_exit,ntvdm_exe_authorize,ntvdm_exe_wow};
    if(!s || ntvdm_exe_lifecycle.owner)return ERROR_INVALID_STATE;
    compat_worker_terminal_events *e=&compat_worker_input_terminal_events;
    DWORD err=common_base_srv_client_worker_controls(&e->server,&e->worker_close,&e->console_close,&ntvdm_exe_lifecycle.task);
    if(err)return err;
    ntvdm_exe_lifecycle.owner=s;
    if(!text)e->console_close=NULL;
    ntvdm_exe_lifecycle.stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!ntvdm_exe_lifecycle.stop)return GetLastError();
    if(text && !(ntvdm_exe_lifecycle.fault=CreateEventW(NULL,TRUE,FALSE,NULL)))return GetLastError();
    compat_command_bind_start(ntvdm_exe_command_start_original,s);
    if(text)compat_base_bind_dos_exit_status(&VdmExitCode);
    compat_worker_bind_control(&hooks);
    return 0;
}
DWORD ntvdm_exe_worker_lifecycle_activate(void)
{
    compat_worker_terminal_events *e=&compat_worker_input_terminal_events;
    if(!ntvdm_exe_lifecycle.owner)return 0;
    if(ntvdm_exe_lifecycle.active || !ntvdm_exe_lifecycle.stop)return ERROR_INVALID_STATE;
    ntvdm_exe_lifecycle.active=TRUE;
    ntvdm_exe_lifecycle.watch=worker_base_input_watch_create(e->console_close,e->worker_close,ntvdm_exe_lifecycle.task,
        ntvdm_exe_lifecycle.stop,ntvdm_exe_fault,ntvdm_exe_console_instruction,ntvdm_exe_worker_instruction,ntvdm_exe_close_task,NULL,ntvdm_exe_lifecycle.owner);
    if(!ntvdm_exe_lifecycle.watch)return GetLastError();
    DWORD rc=ntvdm_exe_lifecycle.fault ? worker_base_input_watch_bind(ntvdm_exe_lifecycle.watch,ntvdm_exe_lifecycle.fault) : 0;
    return rc ? rc : common_base_srv_client_watch_broker(ntvdm_exe_service_lost,ntvdm_exe_lifecycle.owner);
}
void ntvdm_exe_activate_lifecycle(void)
{
    DWORD rc=ntvdm_exe_worker_lifecycle_activate();
    if(!rc)return;
    VdmExitCode=ntvdm_exe_worker_lifecycle_exit_result(rc);
    TerminateVDM();
}
void ntvdm_exe_worker_lifecycle_end(void)
{
    compat_command_bind_start(NULL,NULL);
    compat_base_bind_dos_exit_status(NULL);
    compat_worker_bind_control(NULL);
    common_base_srv_client_stop_broker_watch();
    worker_base_input_watch_destroy(ntvdm_exe_lifecycle.watch);
    if(ntvdm_exe_lifecycle.fault)CloseHandle(ntvdm_exe_lifecycle.fault);
    if(ntvdm_exe_lifecycle.stop)CloseHandle(ntvdm_exe_lifecycle.stop);
    compat_worker_exit_rundown=NULL;
    ZeroMemory(&compat_worker_input_terminal_events,sizeof compat_worker_input_terminal_events);
    ZeroMemory(&ntvdm_exe_lifecycle,sizeof ntvdm_exe_lifecycle);
}
