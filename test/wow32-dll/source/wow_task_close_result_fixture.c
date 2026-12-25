#include "wow32-dll/include/wow_task_termination.h"
#include <stdio.h>
#include "compat/include/thread_start_compat.h"
/* The completion owner schedules a WINAPI start, with no guest runtime here. */
HANDLE __cdecl opennt_create_thread_named(LPSECURITY_ATTRIBUTES sa,SIZE_T n,
    lib_win32_thread_entry entry,void *arg,DWORD flags,PDWORD id,const char *name)
{
    (void)name;
    return (CreateThread)(sa,n,entry.winapi_entry,arg,flags,id);
}

static const uint64_t first_ticket = UINT64_C(0x100000001);
static const uint64_t second_ticket = UINT64_C(0x200000001);
static const USHORT reused_task = 0x1234;
static HANDLE handler_started, handler_release, ticket_reopened;
static volatile LONG handler_result, calls;
static uint64_t reopened_ticket;
static LONG fault,fast_handler;
static HANDLE cleanup_complete;
static LONG allocations,releases,wait_created,wait_closed,fast_armed;
static LONG threads_created,threads_closed;
PVOID WINAPI task_test_alloc(HANDLE heap,DWORD flags,SIZE_T bytes)
{
    PVOID value;
    if(fault==1){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    value=HeapAlloc(heap,flags,bytes);if(value)InterlockedIncrement(&allocations);return value;
}
BOOL WINAPI task_test_free(HANDLE heap,DWORD flags,PVOID value)
{
    BOOL ok=HeapFree(heap,flags,value);
    if(ok)InterlockedIncrement(&releases);
    return ok;
}
PTP_WAIT WINAPI task_test_wait(PTP_WAIT_CALLBACK callback,PVOID context,PTP_CALLBACK_ENVIRON env)
{
    PTP_WAIT value;
    if(fault==2){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    value=CreateThreadpoolWait(callback,context,env);
    if(value)InterlockedIncrement(&wait_created);return value;
}
VOID WINAPI task_test_close_wait(PTP_WAIT value)
{CloseThreadpoolWait(value);InterlockedIncrement(&wait_closed);if(cleanup_complete)SetEvent(cleanup_complete);}
HANDLE WINAPI task_test_thread(LPSECURITY_ATTRIBUTES a,SIZE_T size,LPTHREAD_START_ROUTINE proc,PVOID ctx,DWORD flags,LPDWORD id)
{
    HANDLE thread;
    if(fault==3){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    thread=CreateThread(a,size,proc,ctx,flags,id);
    if(thread)InterlockedIncrement(&threads_created);
    return thread;
}
BOOL WINAPI task_test_close_thread(HANDLE thread)
{
    BOOL closed=CloseHandle(thread);
    if(closed)InterlockedIncrement(&threads_closed);
    return closed;
}
BOOL WINAPI task_test_exit(HANDLE thread,LPDWORD code)
{
    if(fault==4){SetLastError(ERROR_INVALID_HANDLE);return FALSE;}
    return GetExitCodeThread(thread,code);
}
VOID WINAPI task_test_arm(PTP_WAIT wait,HANDLE thread,PFILETIME timeout)
{
    if(fast_handler){
        if(WaitForSingleObject(thread,5000)!=WAIT_OBJECT_0)ExitProcess(20);
        InterlockedIncrement(&fast_armed);
    }
    SetThreadpoolWait(wait,thread,timeout);
}

DWORD WINAPI OpenNtBaseClientFindWowTask(uint64_t identity, USHORT *htask)
{
    *htask = identity == first_ticket || identity == second_ticket ? reused_task : 0;
    return *htask ? ERROR_SUCCESS : ERROR_NOT_FOUND;
}

DWORD WINAPI OpenNtBaseClientFailWowTaskClose(uint64_t identity)
{
    reopened_ticket = identity;
    InterlockedIncrement(&calls);
    SetEvent(ticket_reopened);
    return ERROR_SUCCESS;
}

DWORD WINAPI W32HungAppNotifyThread(UINT htask)
{
    if(fast_handler)return (DWORD)handler_result;
    if (htask != reused_task || !SetEvent(handler_started) ||
        WaitForSingleObject(handler_release, 5000) != WAIT_OBJECT_0)
        return ERROR_INVALID_STATE;
    return (DWORD)InterlockedCompareExchange(&handler_result, 0, 0);
}

int main(int argc,char **argv)
{
    handler_started = CreateEventW(NULL, FALSE, FALSE, NULL);
    handler_release = CreateEventW(NULL, FALSE, FALSE, NULL);
    ticket_reopened = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!handler_started || !handler_release || !ticket_reopened) return 1;

    /* Both tickets resolve to the same guest identity. The starter must
     * reopen only its ticket, even if another close request is waiting. */
    InterlockedExchange(&handler_result, ERROR_CANCELLED);
    if (W32TerminateTaskTicket(0) != ERROR_INVALID_PARAMETER ||
        W32TerminateTaskTicket(3) != ERROR_NOT_FOUND ||
        W32TerminateTaskTicket(first_ticket) ||
        WaitForSingleObject(handler_started, 5000) != WAIT_OBJECT_0 ||
        W32TerminateTaskTicket(3) != ERROR_NOT_FOUND ||
        W32TerminateTaskTicket(first_ticket) != ERROR_BUSY ||
        W32TerminateTaskTicket(second_ticket) != ERROR_BUSY ||
        !SetEvent(handler_release) ||
        WaitForSingleObject(ticket_reopened, 5000) != WAIT_OBJECT_0 ||
        calls != 1 || reopened_ticket != first_ticket)
        return 2;

    InterlockedExchange(&handler_result, ERROR_SUCCESS);
    if (W32TerminateTaskTicket(second_ticket) ||
        WaitForSingleObject(handler_started, 5000) != WAIT_OBJECT_0 ||
        !SetEvent(handler_release) ||
        WaitForSingleObject(ticket_reopened, 500) != WAIT_TIMEOUT || calls != 1)
        return 3;

    if(argc>1) {
        LONG old_calls,i;
        (void)argv;
        cleanup_complete=CreateEventW(NULL,FALSE,FALSE,NULL);
        if(!cleanup_complete)return 4;
        /* Diagnostic builds wrap API boundaries; the ordinary executable
         * above still links the untouched production object. */
        for(i=2;i<=3;++i) {
            fault=(LONG)i;
            if(W32TerminateTaskTicket(first_ticket)!=ERROR_NOT_ENOUGH_MEMORY)return 5;
        }
        /* Heap denial must no longer prevent a close. */
        fault=1;fast_handler=1;
        old_calls=calls;handler_result=ERROR_SUCCESS;
        ResetEvent(cleanup_complete);
        if(W32TerminateTaskTicket(first_ticket) || WaitForSingleObject(cleanup_complete,5000)!=WAIT_OBJECT_0)return 6;
        if(calls!=old_calls || allocations || releases || wait_created!=wait_closed)return 7;
        fault=4;ResetEvent(ticket_reopened);ResetEvent(cleanup_complete);
        if(W32TerminateTaskTicket(first_ticket) || WaitForSingleObject(cleanup_complete,5000)!=WAIT_OBJECT_0 ||
            calls!=old_calls+1 || reopened_ticket!=first_ticket)return 8;
        fault=0;
        for(i=0;i<50;++i) {
            handler_result=i%3==0 ? ERROR_SUCCESS : i%3==1 ? ERROR_CANCELLED : ERROR_INVALID_STATE;
            old_calls=calls;ResetEvent(cleanup_complete);
            if(W32TerminateTaskTicket(first_ticket) || WaitForSingleObject(cleanup_complete,5000)!=WAIT_OBJECT_0 ||
                calls!=old_calls+(handler_result!=ERROR_SUCCESS) || allocations!=releases || wait_created!=wait_closed ||
                threads_created!=threads_closed)return 9;
        }
        if(fast_armed!=52)return 10;
        CloseHandle(cleanup_complete);cleanup_complete=NULL;
        printf("WOW_TASK_CLOSE_FAILURES heap-independent wait thread query fast-arm=52 cycles=50 handles=%ld/%ld balanced=1\n",
            threads_created,threads_closed);
    }
    CloseHandle(ticket_reopened);
    CloseHandle(handler_release);
    CloseHandle(handler_started);
    puts("WOW_TASK_CLOSE_RESULT cancel=original-ticket reused-htask=1 serialized=1 success-reopen=0");
    return 0;
}
