#include "wow32-dll/wow_task_termination.h"
#include <stdio.h>
#include "compat/include/thread_start_compat.h"
/* The completion owner schedules a WINAPI start, with no guest runtime here. */
HANDLE __cdecl compat_runtime_create_thread_named(LPSECURITY_ATTRIBUTES sa,SIZE_T n,
    lib_win32_thread_entry entry,void *arg,DWORD flags,PDWORD id,const char *name)
{
    (void)name;
    return (CreateThread)(sa,n,entry.winapi_entry,arg,flags,id);
}

static const uint64_t wow32_dll_test_first_ticket = UINT64_C(0x100000001);
static const uint64_t wow32_dll_test_second_ticket = UINT64_C(0x200000001);
static const USHORT wow32_dll_test_reused_task = 0x1234;
static HANDLE wow32_dll_test_handler_started, wow32_dll_test_handler_release, wow32_dll_test_ticket_reopened;
static volatile LONG wow32_dll_test_handler_result, wow32_dll_test_calls;
static uint64_t wow32_dll_test_reopened_ticket;
static LONG wow32_dll_test_fault,wow32_dll_test_fast_handler;
static HANDLE wow32_dll_test_cleanup_complete;
static VOID (WINAPI *wow32_dll_test_close)(PTP_WAIT);
static LONG wow32_dll_test_allocations,wow32_dll_test_releases,wow32_dll_test_wait_created,wow32_dll_test_wait_closed,wow32_dll_test_fast_armed;
static LONG wow32_dll_test_threads_created,wow32_dll_test_threads_closed;
PVOID WINAPI wow32_dll_test_task_alloc(HANDLE heap,DWORD flags,SIZE_T bytes)
{
    PVOID value;
    if(wow32_dll_test_fault==1){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    value=HeapAlloc(heap,flags,bytes);if(value)InterlockedIncrement(&wow32_dll_test_allocations);return value;
}
BOOL WINAPI wow32_dll_test_task_free(HANDLE heap,DWORD flags,PVOID value)
{
    BOOL ok=HeapFree(heap,flags,value);
    if(ok)InterlockedIncrement(&wow32_dll_test_releases);
    return ok;
}
PTP_WAIT WINAPI wow32_dll_test_task_wait(PTP_WAIT_CALLBACK callback,PVOID context,PTP_CALLBACK_ENVIRON env)
{
    PTP_WAIT value;
    if(wow32_dll_test_fault==2){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    value=CreateThreadpoolWait(callback,context,env);
    if(value)InterlockedIncrement(&wow32_dll_test_wait_created);return value;
}
VOID WINAPI wow32_dll_test_task_close_wait(PTP_WAIT value)
{
    wow32_dll_test_close(value);
    InterlockedIncrement(&wow32_dll_test_wait_closed);
    SetEvent(wow32_dll_test_cleanup_complete);
}
HANDLE WINAPI wow32_dll_test_task_thread(LPSECURITY_ATTRIBUTES a,SIZE_T size,LPTHREAD_START_ROUTINE proc,PVOID ctx,DWORD flags,LPDWORD id)
{
    HANDLE thread;
    if(wow32_dll_test_fault==3){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    thread=CreateThread(a,size,proc,ctx,flags,id);
    if(thread)InterlockedIncrement(&wow32_dll_test_threads_created);
    return thread;
}
BOOL WINAPI wow32_dll_test_task_close_thread(HANDLE thread)
{
    BOOL closed=CloseHandle(thread);
    if(closed)InterlockedIncrement(&wow32_dll_test_threads_closed);
    return closed;
}
BOOL WINAPI wow32_dll_test_task_exit(HANDLE thread,LPDWORD code)
{
    if(wow32_dll_test_fault==4){SetLastError(ERROR_INVALID_HANDLE);return FALSE;}
    return GetExitCodeThread(thread,code);
}
VOID WINAPI wow32_dll_test_task_arm(PTP_WAIT wait,HANDLE thread,PFILETIME timeout)
{
    if(wow32_dll_test_fast_handler){
        if(WaitForSingleObject(thread,5000)!=WAIT_OBJECT_0)ExitProcess(20);
        InterlockedIncrement(&wow32_dll_test_fast_armed);
    }
    SetThreadpoolWait(wait,thread,timeout);
}

DWORD WINAPI common_base_srv_client_find_wow_task(uint64_t identity, USHORT *htask)
{
    *htask = identity == wow32_dll_test_first_ticket || identity == wow32_dll_test_second_ticket ? wow32_dll_test_reused_task : 0;
    return *htask ? ERROR_SUCCESS : ERROR_NOT_FOUND;
}

DWORD WINAPI common_base_srv_client_fail_wow_task_close(uint64_t identity)
{
    wow32_dll_test_reopened_ticket = identity;
    InterlockedIncrement(&wow32_dll_test_calls);
    SetEvent(wow32_dll_test_ticket_reopened);
    return ERROR_SUCCESS;
}

DWORD WINAPI W32HungAppNotifyThread(UINT htask)
{
    if(wow32_dll_test_fast_handler)return (DWORD)wow32_dll_test_handler_result;
    if (htask != wow32_dll_test_reused_task || !SetEvent(wow32_dll_test_handler_started) ||
        WaitForSingleObject(wow32_dll_test_handler_release, 5000) != WAIT_OBJECT_0)
        return ERROR_INVALID_STATE;
    return (DWORD)InterlockedCompareExchange(&wow32_dll_test_handler_result, 0, 0);
}

int main(int argc,char **argv)
{
    wow32_dll_test_handler_started = CreateEventW(NULL, FALSE, FALSE, NULL);
    wow32_dll_test_handler_release = CreateEventW(NULL, FALSE, FALSE, NULL);
    wow32_dll_test_ticket_reopened = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!wow32_dll_test_handler_started || !wow32_dll_test_handler_release || !wow32_dll_test_ticket_reopened) return 1;

    wow32_dll_test_close=(VOID (WINAPI *)(PTP_WAIT))GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"CloseThreadpoolWait");
    wow32_dll_test_cleanup_complete=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!wow32_dll_test_close || !wow32_dll_test_cleanup_complete)return 4;
    /* Both tickets resolve to the same guest identity. The starter must
     * reopen only its ticket, even if another close request is waiting. */
    InterlockedExchange(&wow32_dll_test_handler_result, ERROR_CANCELLED);
    if (W32TerminateTaskTicket(0) != ERROR_INVALID_PARAMETER ||
        W32TerminateTaskTicket(3) != ERROR_NOT_FOUND ||
        W32TerminateTaskTicket(wow32_dll_test_first_ticket) ||
        WaitForSingleObject(wow32_dll_test_handler_started, 5000) != WAIT_OBJECT_0 ||
        W32TerminateTaskTicket(3) != ERROR_NOT_FOUND ||
        W32TerminateTaskTicket(wow32_dll_test_first_ticket) != ERROR_BUSY ||
        W32TerminateTaskTicket(wow32_dll_test_second_ticket) != ERROR_BUSY ||
        !SetEvent(wow32_dll_test_handler_release) ||
        WaitForSingleObject(wow32_dll_test_ticket_reopened, 5000) != WAIT_OBJECT_0 ||
        WaitForSingleObject(wow32_dll_test_cleanup_complete,5000)!=WAIT_OBJECT_0 ||
        wow32_dll_test_calls != 1 || wow32_dll_test_reopened_ticket != wow32_dll_test_first_ticket)
        return 2;

    InterlockedExchange(&wow32_dll_test_handler_result, ERROR_SUCCESS);
    if (W32TerminateTaskTicket(wow32_dll_test_second_ticket) ||
        WaitForSingleObject(wow32_dll_test_handler_started, 5000) != WAIT_OBJECT_0 ||
        !SetEvent(wow32_dll_test_handler_release) ||
        WaitForSingleObject(wow32_dll_test_cleanup_complete,5000)!=WAIT_OBJECT_0 ||
        WaitForSingleObject(wow32_dll_test_ticket_reopened, 0) != WAIT_TIMEOUT || wow32_dll_test_calls != 1)
        return 3;

    if(argc>1) {
        LONG old_calls,i;
        (void)argv;
        /* Diagnostic builds wrap API boundaries; the ordinary executable
         * above still links the untouched production object. */
        for(i=2;i<=3;++i) {
            wow32_dll_test_fault=(LONG)i;
            if(W32TerminateTaskTicket(wow32_dll_test_first_ticket)!=ERROR_NOT_ENOUGH_MEMORY)return 5;
        }
        /* Heap denial must no longer prevent a close. */
        wow32_dll_test_fault=1;wow32_dll_test_fast_handler=1;
        old_calls=wow32_dll_test_calls;wow32_dll_test_handler_result=ERROR_SUCCESS;
        ResetEvent(wow32_dll_test_cleanup_complete);
        if(W32TerminateTaskTicket(wow32_dll_test_first_ticket) || WaitForSingleObject(wow32_dll_test_cleanup_complete,5000)!=WAIT_OBJECT_0)return 6;
        if(wow32_dll_test_calls!=old_calls || wow32_dll_test_allocations || wow32_dll_test_releases || wow32_dll_test_wait_created!=wow32_dll_test_wait_closed)return 7;
        wow32_dll_test_fault=4;ResetEvent(wow32_dll_test_ticket_reopened);ResetEvent(wow32_dll_test_cleanup_complete);
        if(W32TerminateTaskTicket(wow32_dll_test_first_ticket) || WaitForSingleObject(wow32_dll_test_cleanup_complete,5000)!=WAIT_OBJECT_0 ||
            wow32_dll_test_calls!=old_calls+1 || wow32_dll_test_reopened_ticket!=wow32_dll_test_first_ticket)return 8;
        wow32_dll_test_fault=0;
        for(i=0;i<50;++i) {
            wow32_dll_test_handler_result=i%3==0 ? ERROR_SUCCESS : i%3==1 ? ERROR_CANCELLED : ERROR_INVALID_STATE;
            old_calls=wow32_dll_test_calls;ResetEvent(wow32_dll_test_cleanup_complete);
            if(W32TerminateTaskTicket(wow32_dll_test_first_ticket) || WaitForSingleObject(wow32_dll_test_cleanup_complete,5000)!=WAIT_OBJECT_0 ||
                wow32_dll_test_calls!=old_calls+(wow32_dll_test_handler_result!=ERROR_SUCCESS) || wow32_dll_test_allocations!=wow32_dll_test_releases || wow32_dll_test_wait_created!=wow32_dll_test_wait_closed ||
                wow32_dll_test_threads_created!=wow32_dll_test_threads_closed)return 9;
        }
        if(wow32_dll_test_fast_armed!=52)return 10;
        printf("WOW_TASK_CLOSE_FAILURES heap-independent wait thread query fast-arm=52 cycles=50 handles=%ld/%ld balanced=1\n",
            wow32_dll_test_threads_created,wow32_dll_test_threads_closed);
    }
    CloseHandle(wow32_dll_test_cleanup_complete);
    CloseHandle(wow32_dll_test_ticket_reopened);
    CloseHandle(wow32_dll_test_handler_release);
    CloseHandle(wow32_dll_test_handler_started);
    puts("WOW_TASK_CLOSE_RESULT cancel=original-ticket reused-htask=1 serialized=1 success-reopen=0");
    return 0;
}
