#include "compat/include/mvdm_vm_command_entry.h"
#include "compat/include/mvdm_softpc_event_thread.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/include/mvdm_vm_continuation_store.h"
#include "compat/include/wow_startup_report.h"

mvdm_softpc_terminal_events mvdm_softpc_input_terminal_events;
volatile LONG mvdm_softpc_exit_owner;
BOOL mvdm_softpc_exit_original_ready;
mvdm_vm_rundown *mvdm_softpc_exit_rundown;
static guest_control_fn notify;
static void *owner;
static INIT_ONCE group=INIT_ONCE_STATIC_INIT;
static DWORD result;

void mvdm_softpc_bind_control(guest_control_fn fn,void *arg)
{
    owner=arg;
    notify=fn;
    InitOnceInitialize(&group);
}
static BOOL CALLBACK request_group(PINIT_ONCE once,void *arg,void **ctx)
{
    (void)once;(void)arg;(void)ctx;
    result=notify(owner,MVDM_EXIT_CONSOLE_GROUP,0,0);
    return TRUE;
}
DWORD mvdm_softpc_request_console_exit(void)
{
    if(!notify || !mvdm_softpc_exit_original_ready ||
        !mvdm_softpc_input_terminal_events.console_close)return ERROR_INVALID_STATE;
    return InitOnceExecuteOnce(&group,request_group,NULL,NULL)?result:GetLastError();
}
DWORD WINAPI NtvdmReportWowStartup(ULONG request,USHORT task,BOOL bind)
{
    return notify ? notify(owner,bind?MVDM_WOW_BIND:MVDM_WOW_STARTED,request,task):ERROR_INVALID_STATE;
}

static DWORD permission(DWORD wait)
{
    mvdm_softpc_terminal_events *e=&mvdm_softpc_input_terminal_events;
    HANDLE handles[]={e->server,e->worker_close,e->console_close};
    return WaitForMultipleObjects(e->console_close?3:2,handles,FALSE,wait);
}
BOOL ntvdm_worker_lifecycle_input_terminal(void)
{
    DWORD last=GetLastError();
    BOOL done=mvdm_softpc_input_terminal_events.server && permission(0)<=WAIT_OBJECT_0+2;
    SetLastError(last);
    return done;
}
DWORD WINAPI NtvdmAuthorizeExit(DWORD status)
{
    if(!notify)return status;
    LONG tid=(LONG)GetCurrentThreadId();
    LONG prior=InterlockedCompareExchange(&mvdm_softpc_exit_owner,tid,0);
    if(prior && prior!=tid)Sleep(INFINITE);
    if(!prior){
        DWORD instruction=permission(0);
        if(instruction==WAIT_TIMEOUT){
            notify(owner,MVDM_EXIT_PARTICIPANT,0,0);
            instruction=permission(INFINITE);
        }
        if(instruction==WAIT_OBJECT_0+2 && mvdm_softpc_exit_original_ready &&
           !notify(owner,MVDM_EXIT_CONSOLE_CONTROL,0,0))Sleep(INFINITE);
        if(instruction==WAIT_OBJECT_0 || instruction==WAIT_FAILED){
            notify(owner,MVDM_EXIT_STATUS_ON_LOSS,0,0);
            return ERROR_INVALID_HANDLE;
        }
    }
    return notify(owner,MVDM_EXIT_STATUS,0,0)==ERROR_INVALID_HANDLE?ERROR_INVALID_HANDLE:status;
}
void ntvdm_worker_lifecycle_authorize_exit(void)
{
    NtvdmAuthorizeExit(0);
    if(!notify)return;
    if(mvdm_softpc_exit_rundown){
        if(mvdm_vm_rundown_close(mvdm_softpc_exit_rundown,TRUE))RaiseFailFastException(NULL,NULL,0);
        mvdm_vm_ingress_reset();
    }
    if(notify(owner,MVDM_EXIT_CLOSE_FRONTENDS,0,0))RaiseFailFastException(NULL,NULL,0);
}
