#include <windows.h>
#include <stdio.h>
#include "../../../src/compat/wow/wow_user_session_binding_interface.h"

static compat_host_context compat_wow_test_owner = { .state = COMPAT_WORKER_HOST_CONTEXT_ACTIVE, .epoch = 1 };
static compat_wow_user_runtime compat_wow_test_runtime = COMPAT_WOW_USER_RUNTIME_INITIALIZER;
static compat_wow_user_session_binding compat_wow_test_registration;
static volatile LONG compat_wow_test_errors, compat_wow_test_child_bound;
static BOOL compat_wow_test_refuse_retirement;
static BOOL compat_wow_test_saw_terminal_exit;
static unsigned compat_wow_test_retirement_calls;
static struct compat_wow_user_task_lifecycle { char witness; } compat_wow_test_task_identity;
static BOOL compat_wow_test_refuse_disposal;
static unsigned compat_wow_test_disposal_calls;
static HANDLE compat_wow_test_child_ready, compat_wow_test_child_release;

static BOOL WINAPI compat_wow_test_dispose_lifecycle(struct compat_wow_user_task_lifecycle *context)
{
    if (context != &compat_wow_test_task_identity) return FALSE;
    ++compat_wow_test_disposal_calls;
    if (compat_wow_test_refuse_disposal) { SetLastError(ERROR_BUSY); return FALSE; }
    return TRUE;
}

static BOOL WINAPI compat_wow_test_unbind_lifecycle(compat_wow_user_runtime_thread *binding)
{
    if (!binding || binding->runtime->lifecycle != &compat_wow_test_task_identity) return FALSE;
    ++compat_wow_test_retirement_calls;
    compat_wow_test_saw_terminal_exit = binding->terminal_exit;
    if (compat_wow_test_refuse_retirement) {
        SetLastError(ERROR_BUSY);
        return FALSE;
    }
    return wow_user_runtime_unbind(binding);
}

#define COMPAT_WOW_TEST_CHECK(value) do { if (!(value)) { InterlockedIncrement(&compat_wow_test_errors); \
    printf("FAIL line=%d\n", __LINE__); } } while (0)
#define COMPAT_WOW_TEST_REQUIRE(value) do { if (!(value)) { \
    fprintf(stderr, "Setup or synchronization failed at line %d\n", __LINE__); \
    ExitProcess(4); } } while (0)

static DWORD WINAPI compat_wow_test_child(LPVOID ignored)
{
    compat_wow_user_runtime_thread *binding;
    UNREFERENCED_PARAMETER(ignored);
    COMPAT_WOW_TEST_REQUIRE(compat_worker_host_thread_bind(&compat_wow_test_owner, COMPAT_WORKER_HOST_THREAD_ORIGINAL_WORKER, NULL));
    binding = wow_user_runtime_current();
    COMPAT_WOW_TEST_CHECK(binding != NULL && binding->runtime == &compat_wow_test_runtime);
    InterlockedIncrement(&compat_wow_test_child_bound);
    COMPAT_WOW_TEST_REQUIRE(SetEvent(compat_wow_test_child_ready));
    COMPAT_WOW_TEST_REQUIRE(WaitForSingleObject(compat_wow_test_child_release, 5000) == WAIT_OBJECT_0);
    COMPAT_WOW_TEST_CHECK(compat_worker_host_thread_unbind(&compat_wow_test_owner));
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_current() == NULL);
    return compat_wow_test_errors ? 1 : 0;
}

int __cdecl main(void)
{
    HANDLE thread;
    DWORD exit_code;
    compat_wow_user_runtime_thread existing = {0};
    static const compat_wow_user_runtime_lifecycle_ops no_unbind = { NULL, compat_wow_test_dispose_lifecycle };
    static const compat_wow_user_runtime_lifecycle_ops operations = { compat_wow_test_unbind_lifecycle, compat_wow_test_dispose_lifecycle };
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_session_attach(&compat_wow_test_registration, &compat_wow_test_owner, &compat_wow_test_runtime));
    COMPAT_WOW_TEST_CHECK(GetLastError() == ERROR_INVALID_STATE && !compat_wow_test_registration.registered);
    COMPAT_WOW_TEST_REQUIRE(compat_worker_host_thread_bind(&compat_wow_test_owner, COMPAT_WORKER_HOST_THREAD_MACHINE_ENTRY, NULL));
    COMPAT_WOW_TEST_REQUIRE(compat_wow_user_runtime_initialize(&compat_wow_test_runtime));
    COMPAT_WOW_TEST_REQUIRE(compat_wow_user_runtime_bind(&existing, &compat_wow_test_runtime, NULL, NULL));
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_session_attach(&compat_wow_test_registration, &compat_wow_test_owner, &compat_wow_test_runtime));
    COMPAT_WOW_TEST_CHECK(GetLastError() == ERROR_INVALID_STATE && !compat_wow_test_registration.registered &&
        !compat_wow_test_registration.host && !compat_wow_test_registration.runtime && compat_wow_test_owner.threads.hook_count == 0);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_current() == &existing);
    COMPAT_WOW_TEST_REQUIRE(wow_user_runtime_unbind(&existing));
    COMPAT_WOW_TEST_REQUIRE(compat_wow_user_session_attach(&compat_wow_test_registration, &compat_wow_test_owner, &compat_wow_test_runtime));
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_current() != NULL);
    compat_wow_test_child_ready = CreateEventW(NULL, TRUE, FALSE, NULL);
    compat_wow_test_child_release = CreateEventW(NULL, TRUE, FALSE, NULL);
    COMPAT_WOW_TEST_REQUIRE(compat_wow_test_child_ready && compat_wow_test_child_release);
    thread = CreateThread(NULL, 0, compat_wow_test_child, NULL, 0, NULL);
    COMPAT_WOW_TEST_REQUIRE(thread != NULL);
    COMPAT_WOW_TEST_REQUIRE(WaitForSingleObject(compat_wow_test_child_ready, 5000) == WAIT_OBJECT_0);
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_session_detach(&compat_wow_test_registration));
    COMPAT_WOW_TEST_CHECK(GetLastError() == ERROR_BUSY && compat_wow_test_registration.registered);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_current() != NULL && compat_wow_test_owner.threads.hook_count == 1);
    COMPAT_WOW_TEST_REQUIRE(SetEvent(compat_wow_test_child_release));
    COMPAT_WOW_TEST_REQUIRE(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
    COMPAT_WOW_TEST_CHECK(GetExitCodeThread(thread, &exit_code) && exit_code == 0);
    COMPAT_WOW_TEST_CHECK(CloseHandle(thread));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_child_bound == 1);
    CloseHandle(compat_wow_test_child_ready);
    CloseHandle(compat_wow_test_child_release);
    /* The production unbind callback is fallible. Explicit session detach
     * must not hide rejection, drop the hook, or make a retry impossible. */
    compat_wow_test_runtime.lifecycle = &compat_wow_test_task_identity;
    wow_user_runtime_current()->thread =
        (struct compat_wow_task_order_thread *)&compat_wow_test_task_identity;
    /* Missing lifecycle/operation binding must retain the current thread. */
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_session_detach(&compat_wow_test_registration));
    COMPAT_WOW_TEST_CHECK(GetLastError() == ERROR_INVALID_STATE && compat_wow_test_retirement_calls == 0);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_registration.registered && wow_user_runtime_current() != NULL);
    compat_wow_test_runtime.lifecycle_ops = &no_unbind;
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_session_detach(&compat_wow_test_registration));
    COMPAT_WOW_TEST_CHECK(GetLastError() == ERROR_PROC_NOT_FOUND && compat_wow_test_retirement_calls == 0);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_registration.registered && wow_user_runtime_current() != NULL);
    compat_wow_test_runtime.lifecycle_ops = &operations;
    compat_wow_test_refuse_retirement = TRUE;
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_session_detach(&compat_wow_test_registration));
    COMPAT_WOW_TEST_CHECK(GetLastError() == ERROR_BUSY);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_retirement_calls == 1);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_registration.registered && compat_wow_test_registration.host == &compat_wow_test_owner &&
        compat_wow_test_registration.runtime == &compat_wow_test_runtime);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_owner.threads.hook_count == 1);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_current() != NULL &&
        wow_user_runtime_current()->runtime == &compat_wow_test_runtime);
    /* Terminal failure retains both bindings, but the terminal marker is
     * valid only while the lifecycle callback is executing. */
    COMPAT_WOW_TEST_CHECK(!compat_worker_host_thread_finish(&compat_wow_test_owner));
    COMPAT_WOW_TEST_CHECK(GetLastError() == ERROR_BUSY && compat_wow_test_retirement_calls == 2 && compat_wow_test_saw_terminal_exit);
    COMPAT_WOW_TEST_CHECK(compat_host_context_current() == &compat_wow_test_owner && compat_worker_host_thread_count(&compat_wow_test_owner) == 1);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_current() != NULL && !wow_user_runtime_current()->terminal_exit);
    compat_wow_test_refuse_retirement = FALSE;
    COMPAT_WOW_TEST_REQUIRE(compat_worker_host_thread_unbind(&compat_wow_test_owner));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_retirement_calls == 3 && !compat_wow_test_saw_terminal_exit);
    COMPAT_WOW_TEST_CHECK(compat_host_context_current() == NULL && wow_user_runtime_current() == NULL);
    COMPAT_WOW_TEST_CHECK(compat_worker_host_thread_count(&compat_wow_test_owner) == 0 && compat_wow_test_registration.registered);
    COMPAT_WOW_TEST_REQUIRE(compat_worker_host_thread_bind(&compat_wow_test_owner, COMPAT_WORKER_HOST_THREAD_MACHINE_ENTRY, NULL));
    compat_wow_test_refuse_disposal = TRUE;
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_session_detach(&compat_wow_test_registration));
    COMPAT_WOW_TEST_CHECK(GetLastError() == ERROR_BUSY && compat_wow_test_disposal_calls == 1);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_registration.registered && compat_wow_test_runtime.lifecycle == &compat_wow_test_task_identity);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_owner.threads.hook_count == 1 && wow_user_runtime_current() == NULL);
    COMPAT_WOW_TEST_CHECK(compat_host_context_current() == &compat_wow_test_owner);
    compat_wow_test_refuse_disposal = FALSE;
    COMPAT_WOW_TEST_CHECK(compat_wow_user_session_detach(&compat_wow_test_registration));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_disposal_calls == 2 && compat_wow_test_runtime.lifecycle == NULL && compat_wow_test_runtime.lifecycle_ops == NULL);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_retirement_calls == 3);
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_registration.registered && compat_wow_test_owner.threads.hook_count == 0);
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_current() == NULL);
    COMPAT_WOW_TEST_CHECK(compat_worker_host_thread_unbind(&compat_wow_test_owner));
    compat_worker_host_context_dispose(&compat_wow_test_owner);
    printf("WOW_USER_SESSION_BINDING errors=%ld child=%ld lifecycle=1 attach_rollback=1 terminal_retry=1\n",
        compat_wow_test_errors, compat_wow_test_child_bound);
    return compat_wow_test_errors ? 3 : 0;
}
