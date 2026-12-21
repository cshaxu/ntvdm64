#ifndef TEST_NTVDM_WORKER_LIFECYCLE_FIXTURE_H
#define TEST_NTVDM_WORKER_LIFECYCLE_FIXTURE_H
#include "common/base_srv/base_rpc_client.h"
#include "compat/include/command_process.h"
#include "compat/include/mvdm_softpc_event_thread.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/include/mvdm_vm_continuation_store.h"
#include "compat/include/wow_startup_report.h"
#include "ntvdm-exe/win32/worker_lifecycle.h"
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %d error=%lu\n",__LINE__,GetLastError()); ExitProcess(1); } } while (0)
static session owner;
static HANDLE command_entered, command_release;
static __declspec(thread) DWORD command_caller;
void ntvdm_command_start_original(void *target, compat_command_child_request *request)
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
static __declspec(thread) session *bound;
static HANDLE broker_shutdown,broker_console_close,broker_wow_task_close;
static HANDLE broker_lifetime;
static BOOL lifecycle_wow;
static LONG vm_frontend_closes;
static mvdm_vm_rundown rundown;
static DWORD cleanup_thread;
static volatile LONG rundown_closed;
void mvdm_vm_ingress_reset(void)
{ CHECK(cleanup_thread == GetCurrentThreadId()); }
DWORD mvdm_vm_rundown_close(mvdm_vm_rundown *value, BOOL active)
{
    CHECK(value == &rundown && active && cleanup_thread == GetCurrentThreadId());
    InterlockedIncrement(&rundown_closed);
    return ERROR_SUCCESS;
}
DWORD mvdm_standalone_worker_close_frontends(void)
{
    if (mvdm_softpc_exit_rundown)
        CHECK(cleanup_thread == GetCurrentThreadId() && rundown_closed);
    InterlockedIncrement(&vm_frontend_closes);
    return ERROR_SUCCESS;
}
DWORD OpenNtBaseClientTakeWowTaskClose(uint64_t *identity)
{ (void)identity;return ERROR_NOT_FOUND; }
DWORD WINAPI OpenNtBaseClientFailWowTaskClose(uint64_t identity)
{ (void)identity;return ERROR_NOT_FOUND; }
HANDLE hWOWDll;
static HANDLE console_intent, console_reply;
static volatile LONG console_requests;
DWORD OpenNtBaseClientRequestConsoleExit(void)
{
    CHECK(InterlockedIncrement(&console_requests)==1);
    CHECK(SetEvent(console_intent));
    CHECK(WaitForSingleObject(console_reply,5000)==WAIT_OBJECT_0);
    return ERROR_NOT_READY;
}
DWORD OpenNtBaseClientWorkerIoReleaseEvent(HANDLE *event)
{
    *event=CreateEventW(NULL,TRUE,FALSE,NULL);
    return *event ? ERROR_SUCCESS : GetLastError();
}
static DWORD startup_caller;
static volatile LONG starts, binds;
DWORD WINAPI OpenNtBaseClientWowStarted(ULONG request)
{
    CHECK(startup_caller && startup_caller == GetCurrentThreadId());
    CHECK(request == 0x4321 && !binds);
    return InterlockedIncrement(&starts) == 1 ? ERROR_RETRY : ERROR_SUCCESS;
}

DWORD WINAPI OpenNtBaseClientBindWowTask(ULONG request, USHORT task, uint64_t *ticket)
{
    CHECK(startup_caller == GetCurrentThreadId());
    CHECK(request == 0x4321 && starts == 2);
    if(task == 0x1235)return ERROR_NOT_FOUND;
    CHECK(task == 0x1234);
    *ticket = 1;
    InterlockedIncrement(&binds);
    return ERROR_SUCCESS;
}

DWORD OpenNtBaseClientFailure(DWORD error)
{ return broker_lifetime && WaitForSingleObject(broker_lifetime,0)==WAIT_OBJECT_0 ? ERROR_INVALID_HANDLE : error; }
DWORD OpenNtBaseClientWorkerControls(HANDLE *process,HANDLE *shutdown,HANDLE *console_close,HANDLE *wow_task_close)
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
DWORD OpenNtBaseClientRequestParticipantExit(void)
{
    InterlockedIncrement(&fault_reports);
    CHECK(SetEvent(fault_reported));
    return ERROR_SUCCESS; /* Acceptance deliberately withholds an exit order. */
}
static BOOL hang_close;
UINT VdmExitCode;
static void (*loss_callback)(void *);
static void *loss_context;
static BOOL expect_loss;
DWORD OpenNtBaseClientWatchBroker(void (*lost)(void *),void *context)
{ CHECK(lost && !loss_callback);loss_callback=lost;loss_context=context;return ERROR_SUCCESS; }
void OpenNtBaseClientStopBrokerWatch(void)
{ loss_callback=NULL;loss_context=NULL; }
int session_thread_bind(session *instance) { bound=instance;return 1; }
int session_thread_unbind(session *instance) { CHECK(bound==instance);bound=NULL;return 1; }
BOOL CntrlHandler(ULONG type)
{
    CHECK(type==CTRL_CLOSE_EVENT && bound==&owner);
    cleanup_thread=GetCurrentThreadId();
    ntvdm_worker_lifecycle_authorize_exit();
    CHECK(vm_frontend_closes);
    puts("PASS authenticated root death dispatches original-shape close callback");
    fflush(stdout);
    if (hang_close) Sleep(INFINITE);
    ExitProcess(73); /* Test substitute for original VDM close, not guest proof. */
}
void TerminateVDM(void)
{
    CHECK(bound==&owner);
    ntvdm_worker_lifecycle_authorize_exit();
    CHECK(vm_frontend_closes);
    if(expect_loss){CHECK(VdmExitCode==ERROR_INVALID_HANDLE);puts("PASS service loss reaches original worker cleanup entry with disconnected-port result");fflush(stdout);}
    ExitProcess(74); /* Separate worker-close source entry. */
}
session *__cdecl session_thread_current(void) { return bound; }
#ifndef FIXTURE_USE_HOST_CONTEXT
/* Lifecycle dispatch must not allocate a native child capture. */
int compat_host_context_register(compat_host_context *owner,void (*release)(void *),void *context)
{ (void)owner;(void)release;(void)context; CHECK(FALSE); return 0; }
compat_host_context *__cdecl compat_host_context_current(void)
{ return bound ? &bound->host_context : NULL; }
#endif
#endif
