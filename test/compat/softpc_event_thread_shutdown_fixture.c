#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "compat/include/mvdm_softpc_event_thread.h"

static HANDLE worker, tail_entered, tail_release;
static DWORD worker_result;

static DWORD WINAPI alertable_event_worker(LPVOID unused)
{
    LARGE_INTEGER timeout;
    typedef LONG (NTAPI *delay_fn)(BOOLEAN, LARGE_INTEGER *);
    delay_fn delay = (delay_fn)GetProcAddress(GetModuleHandleA("ntdll.dll"),
        "NtDelayExecution");
    if (!delay) return 2;
    timeout.QuadPart = -50000000;
    SetEvent((HANDLE)unused);
    worker_result = delay(TRUE, &timeout) == 0x101 ? 0u : 1u;
    /* Match the original event worker: close its public handle before the
     * native thread's final unbinding has finished. */
    CloseHandle(worker);
    SetEvent(tail_entered);
    if (WaitForSingleObject(tail_release, 2000) != WAIT_OBJECT_0) return 7;
    return worker_result;
}

static DWORD WINAPI join_worker(LPVOID unused)
{
    (void)unused;
    return mvdm_softpc_event_thread_alert_and_join() ? 0 : 2;
}

static DWORD WINAPI record_resume(LPVOID ready)
{
    return SetEvent(ready) ? 0 : GetLastError();
}

static int close_before_resume(void)
{
    HANDLE ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    HANDLE thread=ready ? CreateThread(NULL,0,record_resume,ready,CREATE_SUSPENDED,NULL) : NULL;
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

    if(argc==2 && !strcmp(argv[1],"--before-resume")) return close_before_resume();
    if(argc!=1) return 2;

    /* A failed capture must not close admission or publish a retained handle. */
    SetLastError(ERROR_SUCCESS);
    if (mvdm_softpc_event_thread_resume(NULL) ||
        GetLastError() != ERROR_INVALID_HANDLE) return 11;

    ready = CreateEvent(NULL, TRUE, FALSE, NULL);
    tail_entered = CreateEvent(NULL, TRUE, FALSE, NULL);
    tail_release = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (!ready || !tail_entered || !tail_release) return 4;
    worker = CreateThread(NULL, 0u, alertable_event_worker, ready, CREATE_SUSPENDED, NULL);
    if (worker == NULL) return 1;
    if (!mvdm_softpc_event_thread_resume(worker)) return 6;
    /* A second resume must not consume an extra suspend count or replace
     * the native completion reference retained by the first call. */
    if (mvdm_softpc_event_thread_resume(worker) ||
        GetLastError() != ERROR_ALREADY_EXISTS) return 12;
    if (WaitForSingleObject(ready, 1000) != WAIT_OBJECT_0) return 5;
    join = CreateThread(NULL, 0, join_worker, NULL, 0, NULL);
    if (!join || WaitForSingleObject(tail_entered, 1000) != WAIT_OBJECT_0) return 8;
    if (WaitForSingleObject(join, 0) != WAIT_TIMEOUT) return 9;
    if (!SetEvent(tail_release) || WaitForSingleObject(join, 1000) != WAIT_OBJECT_0)
        return 10;
    if (!GetExitCodeThread(join, &exit_code) || exit_code || worker_result) return 3;
    if (!mvdm_softpc_event_thread_alert_and_join()) return 13;
    if (mvdm_softpc_event_thread_resume(NULL) ||
        GetLastError() != ERROR_OPERATION_ABORTED) return 14;
    puts("EVENT_ADMISSION failed_capture_retry=1 duplicate_rejected=1 tail_join=1 repeated_join=1 late_resume_rejected=1");
    CloseHandle(join);
    CloseHandle(ready);
    CloseHandle(tail_entered);
    CloseHandle(tail_release);
    return 0;
}
