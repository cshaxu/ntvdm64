#ifndef TEST_NTVDM_WORKER_LIFECYCLE_FIXTURE_H
#define TEST_NTVDM_WORKER_LIFECYCLE_FIXTURE_H
#include "common/base-srv/base_rpc_client_interface.h"
#include "compat/command/command_process_interface.h"
#include "compat/include/mvdm_softpc_event_thread.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/vm/mvdm_vm_continuation_store_interface.h"
#include "compat/wow/wow_startup_report_interface.h"
#include "ntvdm-exe/win32/worker_lifecycle.h"
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %d error=%lu\n",__LINE__,GetLastError()); ExitProcess(1); } } while (0)
static ntvdm_exe_session owner;
static HANDLE command_entered, command_release;
static __declspec(thread) DWORD command_caller;
void ntvdm_exe_command_start_original(void *target, compat_command_child_request *request)
{
    CHECK(command_caller == GetCurrentThreadId());
    request->error = (target == &owner && request->host == &owner.host_context) ?
        ERROR_SUCCESS : ERROR_INVALID_STATE;
    if (command_entered && request->flags == CREATE_SUSPENDED) {
        CHECK(SetEvent(command_entered));
        CHECK(WaitForSingleObject(command_release, 5000) == WAIT_OBJECT_0);
    }
    request->created = !request->error;
}
static __declspec(thread) ntvdm_exe_session *bound;
static HANDLE broker_shutdown,broker_console_close,broker_wow_task_close;
static HANDLE broker_lifetime;
static BOOL lifecycle_wow;
static volatile LONG vm_frontend_closes;
static compat_vm_rundown rundown;
static DWORD cleanup_thread;
static volatile LONG rundown_closed;
void compat_vm_ingress_reset(void)
{
    CHECK(cleanup_thread==GetCurrentThreadId());
    CHECK(InterlockedIncrement(&vm_frontend_closes)==rundown_closed);
}
DWORD compat_vm_rundown_close(compat_vm_rundown *value)
{
    CHECK(value == &rundown && cleanup_thread == GetCurrentThreadId());
    InterlockedIncrement(&rundown_closed);
    return ERROR_SUCCESS;
}
DWORD common_base_srv_client_take_wow_task_close(uint64_t *identity)
{ (void)identity;return ERROR_NOT_FOUND; }
DWORD WINAPI common_base_srv_client_fail_wow_task_close(uint64_t identity)
{ (void)identity;return ERROR_NOT_FOUND; }
HANDLE hWOWDll;
static HANDLE console_intent, console_reply;
static volatile LONG console_requests;
DWORD common_base_srv_client_request_console_exit(void)
{
    CHECK(InterlockedIncrement(&console_requests)==1);
    CHECK(SetEvent(console_intent));
    CHECK(WaitForSingleObject(console_reply,5000)==WAIT_OBJECT_0);
    return ERROR_NOT_READY;
}
static DWORD startup_caller;
static volatile LONG starts, binds;
DWORD WINAPI common_base_srv_client_wow_started(ULONG request)
{
    CHECK(startup_caller && startup_caller == GetCurrentThreadId());
    CHECK(request == 0x4321 && !binds);
    return InterlockedIncrement(&starts) == 1 ? ERROR_RETRY : ERROR_SUCCESS;
}

DWORD WINAPI common_base_srv_client_bind_wow_task(ULONG request, USHORT task, uint64_t *ticket)
{
    CHECK(startup_caller == GetCurrentThreadId());
    CHECK(request == 0x4321 && starts == 2);
    if(task == 0x1235)return ERROR_NOT_FOUND;
    CHECK(task == 0x1234);
    *ticket = 1;
    InterlockedIncrement(&binds);
    return ERROR_SUCCESS;
}

DWORD common_base_srv_client_failure(DWORD error)
{ return broker_lifetime && WaitForSingleObject(broker_lifetime,0)==WAIT_OBJECT_0 ? ERROR_INVALID_HANDLE : error; }
DWORD common_base_srv_client_worker_controls(HANDLE *process,HANDLE *shutdown,HANDLE *console_close,HANDLE *wow_task_close)
{
    if(!broker_lifetime)broker_lifetime=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!broker_shutdown)broker_shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(lifecycle_wow && !broker_wow_task_close)broker_wow_task_close=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!lifecycle_wow && !broker_console_close)broker_console_close=CreateEventW(NULL,TRUE,FALSE,NULL);
    *process=broker_lifetime;*shutdown=broker_shutdown;*console_close=broker_console_close;*wow_task_close=broker_wow_task_close;
    return broker_lifetime && broker_shutdown && (lifecycle_wow ? broker_wow_task_close : broker_console_close) ? ERROR_SUCCESS : GetLastError();
}
static HANDLE fault_reported;
static volatile LONG fault_reports;
DWORD common_base_srv_client_request_participant_exit(void)
{
    InterlockedIncrement(&fault_reports);
    CHECK(SetEvent(fault_reported));
    return ERROR_SUCCESS; /* Acceptance deliberately withholds an exit order. */
}
static BOOL hang_close;
UINT VdmExitCode;
void compat_base_bind_dos_exit_status(const UINT *status)
{
    CHECK(!status || (!lifecycle_wow && status==&VdmExitCode));
}
static void (*loss_callback)(void *);
static void *loss_context;
static BOOL expect_loss;
DWORD common_base_srv_client_watch_broker(void (*lost)(void *),void *context)
{ CHECK(lost && !loss_callback);loss_callback=lost;loss_context=context;return ERROR_SUCCESS; }
void common_base_srv_client_stop_broker_watch(void)
{ loss_callback=NULL;loss_context=NULL; }
int ntvdm_exe_session_thread_bind(ntvdm_exe_session *instance) { bound=instance;return 1; }
int session_thread_unbind(ntvdm_exe_session *instance) { CHECK(bound==instance);bound=NULL;return 1; }
/* The lifecycle unit can observe a cleanup return. The Console client and
 * naturally exiting CPU still require a terminal callback. */
static volatile LONG cleanup_result;
BOOL CntrlHandler(ULONG type)
{
    CHECK(type==CTRL_CLOSE_EVENT && bound==&owner);
    cleanup_thread=GetCurrentThreadId();
    ntvdm_worker_lifecycle_authorize_exit();
    CHECK(vm_frontend_closes==1);
    puts("PASS authenticated root death dispatches original-shape close callback");
    fflush(stdout);
    if (hang_close) Sleep(INFINITE);
    if(!cleanup_result)ExitProcess(73);
    CHECK(InterlockedCompareExchange(&cleanup_result,73,-1)==-1);
    return TRUE;
}
void TerminateVDM(void)
{
    CHECK(bound==&owner);
    ntvdm_worker_lifecycle_authorize_exit();
    CHECK(vm_frontend_closes==!lifecycle_wow);
    if(expect_loss){CHECK(VdmExitCode==ERROR_INVALID_HANDLE);puts("PASS service loss reaches original worker cleanup entry with disconnected-port result");fflush(stdout);}
    if(!cleanup_result)ExitProcess(74);
    CHECK(InterlockedCompareExchange(&cleanup_result,74,-1)==-1);
}
ntvdm_exe_session *__cdecl session_thread_current(void) { return bound; }
#ifndef FIXTURE_USE_HOST_CONTEXT
/* Lifecycle dispatch must not allocate a native child capture. */
int compat_worker_host_context_register(compat_host_context *owner,void (*release)(void *),void *context)
{ (void)owner;(void)release;(void)context; CHECK(FALSE); return 0; }
compat_host_context *__cdecl compat_host_context_current(void)
{ return bound ? &bound->host_context : NULL; }
#endif
#endif
