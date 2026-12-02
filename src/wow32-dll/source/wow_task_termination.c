#include "precomp.h"
#include "wow32-dll/include/wow_task_termination.h"
#include "common/base_srv/base_rpc_client.h"

static INIT_ONCE wow_task_termination_once=INIT_ONCE_STATIC_INIT;
static CRITICAL_SECTION wow_task_termination_lock;
/* W32HungAppNotifyThread owns one source-global completion event and target
 * TDB slot.  USER invokes that registered handler serially; preserve that
 * condition at the project management ingress. */
static uint64_t wow_task_termination_active;

DWORD WINAPI W32HungAppNotifyThread(UINT htask);

typedef struct wow_task_termination_wait {
    uint64_t ticket;
    HANDLE handler;
} wow_task_termination_wait;

static VOID CALLBACK wow_task_termination_wait_for_handler(PTP_CALLBACK_INSTANCE instance,
    PVOID parameter,PTP_WAIT completion,TP_WAIT_RESULT result)
{
    wow_task_termination_wait *wait=parameter;
    DWORD handler_exit;
    BOOL failed;
    (void)instance;
    /* No timeout or rearm: exactly one completion owns the handler/context. */
    if(result!=WAIT_OBJECT_0)RaiseFailFastException(NULL,NULL,0);
    failed=!GetExitCodeThread(wait->handler,&handler_exit) || handler_exit==ERROR_CANCELLED;
    CloseHandle(wait->handler);
    EnterCriticalSection(&wow_task_termination_lock);
    if(wow_task_termination_active==wait->ticket)
        wow_task_termination_active=0;
    LeaveCriticalSection(&wow_task_termination_lock);
    /* A missing exit result is not proof of successful task closure. */
    if(failed)(void)OpenNtBaseClientFailWowTaskClose(wait->ticket);
    CloseThreadpoolWait(completion);
    HeapFree(GetProcessHeap(),0,wait);
}

static BOOL CALLBACK wow_task_termination_initialize(PINIT_ONCE once,
    PVOID parameter,PVOID *context)
{
    (void)once;(void)parameter;(void)context;
    InitializeCriticalSection(&wow_task_termination_lock);
    return TRUE;
}

static BOOL wow_task_termination_ready(void)
{
    return InitOnceExecuteOnce(&wow_task_termination_once,
        wow_task_termination_initialize,NULL,NULL);
}

DWORD WINAPI W32TerminateTaskTicket(uint64_t ticket)
{
    USHORT htask=0;
    DWORD error;
    PTP_WAIT completion=NULL;
    wow_task_termination_wait *wait;
    if(!ticket || !wow_task_termination_ready())return ERROR_INVALID_PARAMETER;
    error=OpenNtBaseClientFindWowTask(ticket,&htask);
    if(error)return error;
    EnterCriticalSection(&wow_task_termination_lock);
    if(wow_task_termination_active) {
        LeaveCriticalSection(&wow_task_termination_lock);
        return ERROR_BUSY;
    }
    wow_task_termination_active=ticket;
    LeaveCriticalSection(&wow_task_termination_lock);
    wait=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*wait));
    if(!wait) { error=ERROR_NOT_ENOUGH_MEMORY;goto failed; }
    wait->ticket=ticket;
    completion=CreateThreadpoolWait(wow_task_termination_wait_for_handler,wait,NULL);
    if(!completion) { error=GetLastError();goto failed; }
    /* The original routine exits its calling thread. Retain its fresh thread;
     * the native wait only observes completion and releases the serial gate. */
    wait->handler=CreateThread(NULL,0,(LPTHREAD_START_ROUTINE)W32HungAppNotifyThread,
        (PVOID)(ULONG_PTR)htask,0,NULL);
    if(!wait->handler) { error=GetLastError();goto failed; }
    /* An already-exited handler remains signaled. Arming transfers ownership;
     * do not access wait afterward, including when completion is immediate. */
    SetThreadpoolWait(completion,wait->handler,NULL);
    return ERROR_SUCCESS;
failed:
    if(completion)CloseThreadpoolWait(completion);
    if(wait)HeapFree(GetProcessHeap(),0,wait);
    EnterCriticalSection(&wow_task_termination_lock);
    if(wow_task_termination_active==ticket)wow_task_termination_active=0;
    LeaveCriticalSection(&wow_task_termination_lock);
    return error;
}
