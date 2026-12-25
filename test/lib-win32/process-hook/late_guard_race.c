/* Deterministic thread-set changes around the experimental late guard. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include "../../support/process-hook/late_guard.h"

static HANDLE lib_win32_process_hook_test_ready, lib_win32_process_hook_test_release_thread, lib_win32_process_hook_test_created;
static DWORD lib_win32_process_hook_test_callback_error;

static DWORD WINAPI lib_win32_process_hook_test_worker(void *unused)
{
    (void)unused;
    if (!SetEvent(lib_win32_process_hook_test_ready)) return GetLastError();
    return WaitForSingleObject(lib_win32_process_hook_test_release_thread, 10000) == WAIT_OBJECT_0 ? 0 : 1;
}

static void lib_win32_process_hook_test_create_during_guard(void)
{
    lib_win32_process_hook_test_created = CreateThread(NULL, 0, lib_win32_process_hook_test_worker, NULL, 0, NULL);
    if (!lib_win32_process_hook_test_created) lib_win32_process_hook_test_callback_error = GetLastError();
    else if (WaitForSingleObject(lib_win32_process_hook_test_ready, 5000) != WAIT_OBJECT_0)
        lib_win32_process_hook_test_callback_error = ERROR_TIMEOUT;
}

static int lib_win32_process_hook_test_exercise(BOOL after_suspend)
{
    process_hook_late_guard guard = { 0 };
    DWORD result, exit_code = 1;
    lib_win32_process_hook_test_ready = CreateEventW(NULL, TRUE, FALSE, NULL);
    lib_win32_process_hook_test_release_thread = CreateEventW(NULL, TRUE, FALSE, NULL);
    lib_win32_process_hook_test_created = NULL;
    lib_win32_process_hook_test_callback_error = 0;
    if (!lib_win32_process_hook_test_ready || !lib_win32_process_hook_test_release_thread) return 1;
    if (after_suspend) process_hook_late_guard_test_after_suspend(lib_win32_process_hook_test_create_during_guard);
    else process_hook_late_guard_test_before_suspend(lib_win32_process_hook_test_create_during_guard);
    result = process_hook_late_guard_begin(&guard, NULL, 0);
    process_hook_late_guard_test_before_suspend(NULL);
    process_hook_late_guard_test_after_suspend(NULL);
    if (result == ERROR_SUCCESS) (void)process_hook_late_guard_end(&guard);
    if (lib_win32_process_hook_test_created) {
        SetEvent(lib_win32_process_hook_test_release_thread);
        if (WaitForSingleObject(lib_win32_process_hook_test_created, 5000) == WAIT_OBJECT_0)
            GetExitCodeThread(lib_win32_process_hook_test_created, &exit_code);
        CloseHandle(lib_win32_process_hook_test_created);
    }
    CloseHandle(lib_win32_process_hook_test_ready);
    CloseHandle(lib_win32_process_hook_test_release_thread);
    if (lib_win32_process_hook_test_callback_error || !lib_win32_process_hook_test_created || exit_code || result != ERROR_RETRY ||
            guard.threads || guard.count || guard.suspended || guard.snapshots) {
        fprintf(stderr, "FAIL after=%d result=%lu callback=%lu worker=%lu\n",
            after_suspend, result, lib_win32_process_hook_test_callback_error, exit_code);
        return 1;
    }
    printf("PASS new thread %s suspension rejected and guard released\n",
        after_suspend ? "after" : "before");
    return 0;
}

int main(void)
{
    if (lib_win32_process_hook_test_exercise(FALSE) || lib_win32_process_hook_test_exercise(TRUE)) return 1;
    return 0;
}
