#include <windows.h>
#include <stdio.h>
#include "../../../src/compat/wow/wow_user_session_binding_interface.h"

static compat_wow_user_runtime compat_wow_test_runtime = COMPAT_WOW_USER_RUNTIME_INITIALIZER;
static volatile LONG compat_wow_test_errors, compat_wow_test_peer_entered;
static HANDLE compat_wow_test_begin_peer, compat_wow_test_peer_done;

#define COMPAT_WOW_TEST_CHECK(value) do { if (!(value)) { InterlockedIncrement(&compat_wow_test_errors); \
    printf("FAIL line=%d\\n", __LINE__); } } while (0)

static DWORD WINAPI compat_wow_test_peer(LPVOID ignored)
{
    compat_wow_user_runtime_thread binding = {0};
    UNREFERENCED_PARAMETER(ignored);
    COMPAT_WOW_TEST_CHECK(compat_wow_user_runtime_bind(&binding, &compat_wow_test_runtime, NULL, NULL));
    COMPAT_WOW_TEST_CHECK(WaitForSingleObject(compat_wow_test_begin_peer, 5000) == WAIT_OBJECT_0);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_enter(&binding));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_runtime.owner_thread_id == GetCurrentThreadId());
    InterlockedIncrement(&compat_wow_test_peer_entered);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_leave(&binding));
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_unbind(&binding));
    COMPAT_WOW_TEST_CHECK(SetEvent(compat_wow_test_peer_done));
    return compat_wow_test_errors ? 1 : 0;
}

int __cdecl main(void)
{
    compat_wow_user_runtime_thread caller = {0};
    HANDLE thread;
    DWORD exit_code;
    compat_wow_test_begin_peer = CreateEventA(NULL, TRUE, FALSE, NULL);
    compat_wow_test_peer_done = CreateEventA(NULL, TRUE, FALSE, NULL);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_begin_peer && compat_wow_test_peer_done);
    COMPAT_WOW_TEST_CHECK(compat_wow_user_runtime_initialize(&compat_wow_test_runtime));
    COMPAT_WOW_TEST_CHECK(compat_wow_user_runtime_bind(&caller, &compat_wow_test_runtime, NULL, NULL));
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_current() == &caller);
    thread = CreateThread(NULL, 0, compat_wow_test_peer, NULL, 0, NULL);
    COMPAT_WOW_TEST_CHECK(thread != NULL);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_enter(&caller));
    COMPAT_WOW_TEST_CHECK(!wow_user_runtime_unbind(&caller));
    COMPAT_WOW_TEST_CHECK(!wow_user_runtime_enter(&caller));
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_leave_for_callout(&caller));
    COMPAT_WOW_TEST_CHECK(SetEvent(compat_wow_test_begin_peer));
    COMPAT_WOW_TEST_CHECK(WaitForSingleObject(compat_wow_test_peer_done, 5000) == WAIT_OBJECT_0);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_reenter_after_callout(&caller));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_runtime.owner_thread_id == GetCurrentThreadId());
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_leave(&caller));
    COMPAT_WOW_TEST_CHECK(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
    COMPAT_WOW_TEST_CHECK(GetExitCodeThread(thread, &exit_code) && exit_code == 0);
    COMPAT_WOW_TEST_CHECK(CloseHandle(thread));
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_unbind(&caller));
    COMPAT_WOW_TEST_CHECK(CloseHandle(compat_wow_test_begin_peer));
    COMPAT_WOW_TEST_CHECK(CloseHandle(compat_wow_test_peer_done));
    printf("WOW_USER_RUNTIME errors=%ld peer=%ld callout_reacquire=1\n",
        compat_wow_test_errors, compat_wow_test_peer_entered);
    return compat_wow_test_errors ? 3 : 0;
}
