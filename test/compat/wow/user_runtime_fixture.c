#include <windows.h>
#include <stdio.h>
#include "../../../src/compat/wow/wow_user_session_binding_interface.h"

static compat_wow_user_runtime compat_wow_test_runtime = COMPAT_WOW_USER_RUNTIME_INITIALIZER;
static volatile LONG compat_wow_test_errors, compat_wow_test_peer_entered;
static HANDLE compat_wow_test_begin_peer;

#define COMPAT_WOW_TEST_CHECK(value) do { if (!(value)) { InterlockedIncrement(&compat_wow_test_errors); \
    printf("FAIL line=%d\n", __LINE__); } } while (0)

static DWORD WINAPI compat_wow_test_peer(LPVOID context)
{
    compat_wow_user_runtime_thread binding = {0};
    compat_wow_user_runtime_thread *caller = context;
    COMPAT_WOW_TEST_CHECK(compat_wow_user_runtime_bind(&binding, &compat_wow_test_runtime, NULL, NULL));
    COMPAT_WOW_TEST_CHECK(WaitForSingleObject(compat_wow_test_begin_peer, 5000) == WAIT_OBJECT_0);
    /* The lock is free, but a peer cannot replace the caller's task or unbind it. */
    COMPAT_WOW_TEST_CHECK(!wow_user_runtime_set_context(caller, NULL, NULL) && GetLastError() == ERROR_INVALID_STATE);
    COMPAT_WOW_TEST_CHECK(!wow_user_runtime_unbind(caller) && GetLastError() == ERROR_INVALID_STATE);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_current() == &binding);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_enter(&binding));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_runtime.owner_thread_id == GetCurrentThreadId());
    InterlockedIncrement(&compat_wow_test_peer_entered);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_leave(&binding));
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_unbind(&binding));
    return compat_wow_test_errors ? 1 : 0;
}

int __cdecl main(void)
{
    compat_wow_user_runtime_thread caller = {0};
    struct compat_wow_task_order_thread *task = (void *)&caller;
    struct compat_wow_class_client_context *classes = (void *)&compat_wow_test_runtime;
    HANDLE thread;
    DWORD exit_code;
    compat_wow_test_begin_peer = CreateEventA(NULL, TRUE, FALSE, NULL);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_begin_peer);
    COMPAT_WOW_TEST_CHECK(compat_wow_user_runtime_bind(&caller, &compat_wow_test_runtime, task, classes));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_runtime.process_id == GetCurrentProcessId());
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_current() == &caller);
    thread = CreateThread(NULL, 0, compat_wow_test_peer, &caller, 0, NULL);
    COMPAT_WOW_TEST_CHECK(thread != NULL);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_enter(&caller));
    COMPAT_WOW_TEST_CHECK(!wow_user_runtime_unbind(&caller) && GetLastError() == ERROR_INVALID_STATE);
    COMPAT_WOW_TEST_CHECK(!wow_user_runtime_enter(&caller) && GetLastError() == ERROR_INVALID_STATE);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_leave_for_callout(&caller));
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_runtime.owner_thread_id && !caller.exclusive_held);
    COMPAT_WOW_TEST_CHECK(SetEvent(compat_wow_test_begin_peer));
    COMPAT_WOW_TEST_CHECK(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
    COMPAT_WOW_TEST_CHECK(GetExitCodeThread(thread, &exit_code) && exit_code == 0);
    COMPAT_WOW_TEST_CHECK(CloseHandle(thread));
    COMPAT_WOW_TEST_CHECK(caller.thread == task && caller.classes == classes);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_reenter_after_callout(&caller));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_runtime.owner_thread_id == GetCurrentThreadId());
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_leave(&caller));
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_unbind(&caller));
    COMPAT_WOW_TEST_CHECK(!caller.runtime && !caller.thread && !caller.classes && !wow_user_runtime_current());
    COMPAT_WOW_TEST_CHECK(CloseHandle(compat_wow_test_begin_peer));
    printf("WOW_USER_RUNTIME errors=%ld peer=%ld callout_reacquire=1\n",
        compat_wow_test_errors, compat_wow_test_peer_entered);
    return compat_wow_test_errors ? 3 : 0;
}
