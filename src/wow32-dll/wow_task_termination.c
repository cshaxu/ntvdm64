#include "precomp.h"
#include "wow32-dll/wow_task_termination.h"
#include "common/base-srv/base_rpc_client_interface.h"

DWORD WINAPI W32HungAppNotifyThread(UINT htask);

/* XP has one notification event and one target TDB. Only the admitted
 * handler and its one-shot completion may access the slot. */
static volatile LONG wow32_dll_wow_task_termination_busy;
static uint64_t wow32_dll_closing_ticket;
static HANDLE wow32_dll_closing_thread;

static DWORD WINAPI wow32_dll_notify_task(void *context)
{
    return W32HungAppNotifyThread((USHORT)(ULONG_PTR)context);
}

static VOID CALLBACK wow32_dll_notify_done(PTP_CALLBACK_INSTANCE instance,void *context,
    PTP_WAIT wait,TP_WAIT_RESULT result)
{
    DWORD code;
    uint64_t ticket=wow32_dll_closing_ticket;
    (void)instance;
    (void)context;
    if(result!=WAIT_OBJECT_0)RaiseFailFastException(NULL,NULL,0);
    BOOL failed=!GetExitCodeThread(wow32_dll_closing_thread,&code) || code!=ERROR_SUCCESS;
    CloseHandle(wow32_dll_closing_thread);
    InterlockedExchange(&wow32_dll_wow_task_termination_busy,0);
    /* Another request may now own the slot, even with the same HTASK. */
    if(failed)(void)common_base_srv_client_fail_wow_task_close(ticket);
    CloseThreadpoolWait(wait);
}

DWORD WINAPI W32TerminateTaskTicket(uint64_t ticket)
{
    USHORT task;
    if(!ticket)return ERROR_INVALID_PARAMETER;
    DWORD error=common_base_srv_client_find_wow_task(ticket,&task);
    if(error)return error;
    if(InterlockedCompareExchange(&wow32_dll_wow_task_termination_busy,1,0))return ERROR_BUSY;

    PTP_WAIT wait=CreateThreadpoolWait(wow32_dll_notify_done,NULL,NULL);
    if(wait) {
        /* The XP handler can exit its thread. Arm only after both fields
         * are ready. Even a thread that already exited remains signaled. */
        wow32_dll_closing_ticket=ticket;
        wow32_dll_closing_thread=CreateThread(NULL,0,wow32_dll_notify_task,(void *)(ULONG_PTR)task,0,NULL);
        if(wow32_dll_closing_thread) {
            SetThreadpoolWait(wait,wow32_dll_closing_thread,NULL);
            return ERROR_SUCCESS;
        }
    }
    error=GetLastError();
    if(wait)CloseThreadpoolWait(wait);
    InterlockedExchange(&wow32_dll_wow_task_termination_busy,0);
    return error;
}
