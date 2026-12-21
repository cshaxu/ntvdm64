#include "precomp.h"
#include "wow32-dll/include/wow_task_termination.h"
#include "common/base_srv/base_rpc_client.h"

/* W32HungAppNotifyThread owns one source-global completion event and target
 * TDB slot.  USER invokes that registered handler serially; preserve that
 * condition at the project management ingress. */
static volatile LONG wow_task_termination_busy;

DWORD WINAPI W32HungAppNotifyThread(UINT htask);

typedef struct wow_task_termination_wait {
    uint64_t ticket;
    HANDLE handler;
    USHORT htask;
} wow_task_termination_wait;

static DWORD WINAPI terminate_task(void *context)
{
    wow_task_termination_wait *wait=context;
    return W32HungAppNotifyThread(wait->htask);
}

static VOID CALLBACK wow_task_termination_wait_for_handler(PTP_CALLBACK_INSTANCE instance,
    PVOID parameter,PTP_WAIT completion,TP_WAIT_RESULT result)
{
    wow_task_termination_wait *wait=parameter;
    DWORD handler_exit;
    BOOL failed;
    (void)instance;
    /* No timeout or rearm: exactly one completion owns the handler/context. */
    if(result!=WAIT_OBJECT_0)RaiseFailFastException(NULL,NULL,0);
    failed=!GetExitCodeThread(wait->handler,&handler_exit) || handler_exit!=ERROR_SUCCESS;
    CloseHandle(wait->handler);
    InterlockedExchange(&wow_task_termination_busy,0);
    /* A failed owner bind exits before the handler can run. */
    if(failed)(void)OpenNtBaseClientFailWowTaskClose(wait->ticket);
    CloseThreadpoolWait(completion);
    HeapFree(GetProcessHeap(),0,wait);
}

DWORD WINAPI W32TerminateTaskTicket(uint64_t ticket)
{
    USHORT htask=0;
    DWORD error;
    PTP_WAIT completion=NULL;
    wow_task_termination_wait *wait;
    if(!ticket)return ERROR_INVALID_PARAMETER;
    error=OpenNtBaseClientFindWowTask(ticket,&htask);
    if(error)return error;
    if(InterlockedCompareExchange(&wow_task_termination_busy,1,0))return ERROR_BUSY;
    wait=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*wait));
    if(!wait) { error=ERROR_NOT_ENOUGH_MEMORY;goto failed; }
    wait->ticket=ticket;
    completion=CreateThreadpoolWait(wow_task_termination_wait_for_handler,wait,NULL);
    if(!completion) { error=GetLastError();goto failed; }
    /* The original routine exits its calling thread. Retain its fresh thread;
     * the native wait only observes completion and releases the serial gate. */
    wait->htask=htask;
    wait->handler=CreateThread(NULL,0,terminate_task,wait,0,NULL);
    if(!wait->handler) { error=GetLastError();goto failed; }
    /* An already-exited handler remains signaled. Arming transfers ownership;
     * do not access wait afterward, including when completion is immediate. */
    SetThreadpoolWait(completion,wait->handler,NULL);
    return ERROR_SUCCESS;
failed:
    if(completion)CloseThreadpoolWait(completion);
    if(wait)HeapFree(GetProcessHeap(),0,wait);
    InterlockedExchange(&wow_task_termination_busy,0);
    return error;
}
