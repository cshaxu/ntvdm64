#include <windows.h>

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

int main(void)
{
    HANDLE ready, join;
    DWORD exit_code;

    ready = CreateEvent(NULL, TRUE, FALSE, NULL);
    tail_entered = CreateEvent(NULL, TRUE, FALSE, NULL);
    tail_release = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (!ready || !tail_entered || !tail_release) return 4;
    worker = CreateThread(NULL, 0u, alertable_event_worker, ready, CREATE_SUSPENDED, NULL);
    if (worker == NULL) return 1;
    if (!mvdm_softpc_event_thread_resume(worker)) return 6;
    if (WaitForSingleObject(ready, 1000) != WAIT_OBJECT_0) return 5;
    join = CreateThread(NULL, 0, join_worker, NULL, 0, NULL);
    if (!join || WaitForSingleObject(tail_entered, 1000) != WAIT_OBJECT_0) return 8;
    if (WaitForSingleObject(join, 0) != WAIT_TIMEOUT) return 9;
    if (!SetEvent(tail_release) || WaitForSingleObject(join, 1000) != WAIT_OBJECT_0)
        return 10;
    if (!GetExitCodeThread(join, &exit_code) || exit_code || worker_result) return 3;
    CloseHandle(join);
    CloseHandle(ready);
    CloseHandle(tail_entered);
    CloseHandle(tail_release);
    return 0;
}
