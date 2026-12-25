#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "compat/include/mvdm_softpc_event_thread.h"

static HANDLE compat_worker_test_worker, compat_worker_test_tail_entered, compat_worker_test_tail_release;
static DWORD compat_worker_test_worker_result;

static DWORD WINAPI compat_worker_test_alertable_event_worker(LPVOID unused)
{
    LARGE_INTEGER timeout;
    typedef LONG (NTAPI *compat_worker_test_delay_fn)(BOOLEAN, LARGE_INTEGER *);
    compat_worker_test_delay_fn delay = (compat_worker_test_delay_fn)GetProcAddress(GetModuleHandleA("ntdll.dll"),
        "NtDelayExecution");
    if (!delay) return 2;
    timeout.QuadPart = -50000000;
    SetEvent((HANDLE)unused);
    compat_worker_test_worker_result = delay(TRUE, &timeout) == 0x101 ? 0u : 1u;
    /* Match the original event worker: close its public handle before the
     * native thread's final unbinding has finished. */
    CloseHandle(compat_worker_test_worker);
    SetEvent(compat_worker_test_tail_entered);
    if (WaitForSingleObject(compat_worker_test_tail_release, 2000) != WAIT_OBJECT_0) return 7;
    return compat_worker_test_worker_result;
}

static DWORD WINAPI compat_worker_test_join_worker(LPVOID unused)
{
    (void)unused;
    return mvdm_softpc_event_thread_alert_and_join() ? 0 : 2;
}

static DWORD WINAPI compat_worker_test_record_resume(LPVOID ready)
{
    return SetEvent(ready) ? 0 : GetLastError();
}

static int compat_worker_test_close_before_resume(void)
{
    HANDLE ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    HANDLE thread=ready ? CreateThread(NULL,0,compat_worker_test_record_resume,ready,CREATE_SUSPENDED,NULL) : NULL;
    DWORD exit_code;
    if(!thread) return 15;
    if(mvdm_softpc_event_thread_resume(NULL) || GetLastError()!=ERROR_INVALID_HANDLE) return 16;
    if(!mvdm_softpc_event_thread_alert_and_join() || !mvdm_softpc_event_thread_alert_and_join()) return 17;
    if(mvdm_softpc_event_thread_resume(thread) || GetLastError()!=ERROR_OPERATION_ABORTED) return 18;
    if(WaitForSingleObject(ready,0)!=WAIT_TIMEOUT || WaitForSingleObject(thread,0)!=WAIT_TIMEOUT) return 19;
    /* Verify the original suspend count, then retire the fixture-owned thread. */
    if(ResumeThread(thread)!=1 || WaitForSingleObject(thread,2000)!=WAIT_OBJECT_0 ||
        !GetExitCodeThread(thread,&exit_code) || exit_code ||
        WaitForSingleObject(ready,0)!=WAIT_OBJECT_0) return 20;
    CloseHandle(thread);
    CloseHandle(ready);
    puts("EVENT_BEFORE_RESUME unstarted=1 repeated_join=1 late_resume_rejected=1 suspend_count_preserved=1");
    return 0;
}

int main(int argc,char **argv)
{
    HANDLE ready, join;
    DWORD exit_code;

    if(argc==2 && !strcmp(argv[1],"--before-resume")) return compat_worker_test_close_before_resume();
    if(argc!=1) return 2;

    /* A failed capture must not close admission or publish a retained handle. */
    SetLastError(ERROR_SUCCESS);
    if (mvdm_softpc_event_thread_resume(NULL) ||
        GetLastError() != ERROR_INVALID_HANDLE) return 11;

    ready = CreateEvent(NULL, TRUE, FALSE, NULL);
    compat_worker_test_tail_entered = CreateEvent(NULL, TRUE, FALSE, NULL);
    compat_worker_test_tail_release = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (!ready || !compat_worker_test_tail_entered || !compat_worker_test_tail_release) return 4;
    compat_worker_test_worker = CreateThread(NULL, 0u, compat_worker_test_alertable_event_worker, ready, CREATE_SUSPENDED, NULL);
    if (compat_worker_test_worker == NULL) return 1;
    if (!mvdm_softpc_event_thread_resume(compat_worker_test_worker)) return 6;
    /* A second resume must not consume an extra suspend count or replace
     * the native completion reference retained by the first call. */
    if (mvdm_softpc_event_thread_resume(compat_worker_test_worker) ||
        GetLastError() != ERROR_ALREADY_EXISTS) return 12;
    if (WaitForSingleObject(ready, 1000) != WAIT_OBJECT_0) return 5;
    join = CreateThread(NULL, 0, compat_worker_test_join_worker, NULL, 0, NULL);
    if (!join || WaitForSingleObject(compat_worker_test_tail_entered, 1000) != WAIT_OBJECT_0) return 8;
    if (WaitForSingleObject(join, 0) != WAIT_TIMEOUT) return 9;
    if (!SetEvent(compat_worker_test_tail_release) || WaitForSingleObject(join, 1000) != WAIT_OBJECT_0)
        return 10;
    if (!GetExitCodeThread(join, &exit_code) || exit_code || compat_worker_test_worker_result) return 3;
    if (!mvdm_softpc_event_thread_alert_and_join()) return 13;
    if (mvdm_softpc_event_thread_resume(NULL) ||
        GetLastError() != ERROR_OPERATION_ABORTED) return 14;
    puts("EVENT_ADMISSION failed_capture_retry=1 duplicate_rejected=1 tail_join=1 repeated_join=1 late_resume_rejected=1");
    CloseHandle(join);
    CloseHandle(ready);
    CloseHandle(compat_worker_test_tail_entered);
    CloseHandle(compat_worker_test_tail_release);
    return 0;
}
