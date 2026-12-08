#include <windows.h>
#include <stdio.h>
#include "wow_user_session_binding.h"

static compat_host_context owner = { .state = COMPAT_HOST_CONTEXT_ACTIVE, .epoch = 1 };
static wow_user_runtime runtime = WOW_USER_RUNTIME_INITIALIZER;
static wow_user_session_binding registration;
static volatile LONG errors, child_bound;
static BOOL refuse_retirement;
static BOOL saw_terminal_exit;
static unsigned retirement_calls;
static char task_identity;
static BOOL refuse_disposal;
static unsigned disposal_calls;
static HANDLE child_ready, child_release;

static BOOL WINAPI dispose_lifecycle(struct wow_user_task_lifecycle *context)
{
    if ((PVOID)context != &task_identity) return FALSE;
    ++disposal_calls;
    if (refuse_disposal) { SetLastError(ERROR_BUSY); return FALSE; }
    runtime.lifecycle = NULL;
    runtime.lifecycle_ops = NULL;
    return TRUE;
}

static BOOL WINAPI unbind_lifecycle(wow_user_runtime_thread *binding)
{
    if (!binding || binding->runtime->lifecycle != &task_identity) return FALSE;
    ++retirement_calls;
    saw_terminal_exit = binding->terminal_exit;
    if (refuse_retirement) {
        SetLastError(ERROR_BUSY);
        return FALSE;
    }
    return wow_user_runtime_unbind(binding);
}

#define CHECK(value) do { if (!(value)) { InterlockedIncrement(&errors); \
    printf("FAIL line=%d\n", __LINE__); } } while (0)
#define REQUIRE(value) do { if (!(value)) { \
    fprintf(stderr, "Setup or synchronization failed at line %d\n", __LINE__); \
    ExitProcess(4); } } while (0)

static DWORD WINAPI child(LPVOID ignored)
{
    wow_user_runtime_thread *binding;
    UNREFERENCED_PARAMETER(ignored);
    REQUIRE(compat_host_thread_bind(&owner, COMPAT_HOST_THREAD_ORIGINAL_WORKER, NULL));
    binding = wow_user_runtime_current();
    CHECK(binding != NULL && binding->runtime == &runtime);
    InterlockedIncrement(&child_bound);
    REQUIRE(SetEvent(child_ready));
    REQUIRE(WaitForSingleObject(child_release, 5000) == WAIT_OBJECT_0);
    CHECK(compat_host_thread_unbind(&owner));
    CHECK(wow_user_runtime_current() == NULL);
    return errors ? 1 : 0;
}

int __cdecl main(void)
{
    HANDLE thread;
    DWORD exit_code;
    wow_user_runtime_thread existing = {0};
    static const wow_user_runtime_lifecycle_ops no_unbind = { NULL, dispose_lifecycle };
    static const wow_user_runtime_lifecycle_ops operations = { unbind_lifecycle, dispose_lifecycle };
    CHECK(!wow_user_session_attach(&registration, &owner, &runtime));
    CHECK(GetLastError() == ERROR_INVALID_STATE && !registration.registered);
    REQUIRE(compat_host_thread_bind(&owner, COMPAT_HOST_THREAD_MACHINE_ENTRY, NULL));
    REQUIRE(wow_user_runtime_initialize(&runtime));
    REQUIRE(wow_user_runtime_bind(&existing, &runtime, NULL, NULL));
    CHECK(!wow_user_session_attach(&registration, &owner, &runtime));
    CHECK(GetLastError() == ERROR_INVALID_STATE && !registration.registered &&
        !registration.host && !registration.runtime && owner.threads.hook_count == 0);
    CHECK(wow_user_runtime_current() == &existing);
    REQUIRE(wow_user_runtime_unbind(&existing));
    REQUIRE(wow_user_session_attach(&registration, &owner, &runtime));
    CHECK(wow_user_runtime_current() != NULL);
    child_ready = CreateEventW(NULL, TRUE, FALSE, NULL);
    child_release = CreateEventW(NULL, TRUE, FALSE, NULL);
    REQUIRE(child_ready && child_release);
    thread = CreateThread(NULL, 0, child, NULL, 0, NULL);
    REQUIRE(thread != NULL);
    REQUIRE(WaitForSingleObject(child_ready, 5000) == WAIT_OBJECT_0);
    CHECK(!wow_user_session_detach(&registration));
    CHECK(GetLastError() == ERROR_BUSY && registration.registered);
    CHECK(wow_user_runtime_current() != NULL && owner.threads.hook_count == 1);
    REQUIRE(SetEvent(child_release));
    REQUIRE(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(thread, &exit_code) && exit_code == 0);
    CHECK(CloseHandle(thread));
    CHECK(child_bound == 1);
    CloseHandle(child_ready);
    CloseHandle(child_release);
    /* The production unbind callback is fallible. Explicit session detach
     * must not hide rejection, drop the hook, or make a retry impossible. */
    runtime.lifecycle = &task_identity;
    wow_user_runtime_current()->thread =
        (struct wow_task_order_thread *)&task_identity;
    /* Missing lifecycle/operation binding must retain the current thread. */
    CHECK(!wow_user_session_detach(&registration));
    CHECK(GetLastError() == ERROR_INVALID_STATE && retirement_calls == 0);
    CHECK(registration.registered && wow_user_runtime_current() != NULL);
    runtime.lifecycle_ops = &no_unbind;
    CHECK(!wow_user_session_detach(&registration));
    CHECK(GetLastError() == ERROR_PROC_NOT_FOUND && retirement_calls == 0);
    CHECK(registration.registered && wow_user_runtime_current() != NULL);
    runtime.lifecycle_ops = &operations;
    refuse_retirement = TRUE;
    CHECK(!wow_user_session_detach(&registration));
    CHECK(GetLastError() == ERROR_BUSY);
    CHECK(retirement_calls == 1);
    CHECK(registration.registered && registration.host == &owner &&
        registration.runtime == &runtime);
    CHECK(owner.threads.hook_count == 1);
    CHECK(wow_user_runtime_current() != NULL &&
        wow_user_runtime_current()->runtime == &runtime);
    /* Terminal failure retains both bindings, but the terminal marker is
     * valid only while the lifecycle callback is executing. */
    CHECK(!compat_host_thread_finish(&owner));
    CHECK(GetLastError() == ERROR_BUSY && retirement_calls == 2 && saw_terminal_exit);
    CHECK(compat_host_context_current() == &owner && compat_host_thread_count(&owner) == 1);
    CHECK(wow_user_runtime_current() != NULL && !wow_user_runtime_current()->terminal_exit);
    refuse_retirement = FALSE;
    REQUIRE(compat_host_thread_unbind(&owner));
    CHECK(retirement_calls == 3 && !saw_terminal_exit);
    CHECK(compat_host_context_current() == NULL && wow_user_runtime_current() == NULL);
    CHECK(compat_host_thread_count(&owner) == 0 && registration.registered);
    REQUIRE(compat_host_thread_bind(&owner, COMPAT_HOST_THREAD_MACHINE_ENTRY, NULL));
    refuse_disposal = TRUE;
    CHECK(!wow_user_session_detach(&registration));
    CHECK(GetLastError() == ERROR_BUSY && disposal_calls == 1);
    CHECK(registration.registered && runtime.lifecycle == &task_identity);
    CHECK(owner.threads.hook_count == 1 && wow_user_runtime_current() == NULL);
    CHECK(compat_host_context_current() == &owner);
    refuse_disposal = FALSE;
    CHECK(wow_user_session_detach(&registration));
    CHECK(disposal_calls == 2 && runtime.lifecycle == NULL && runtime.lifecycle_ops == NULL);
    CHECK(retirement_calls == 3);
    CHECK(!registration.registered && owner.threads.hook_count == 0);
    CHECK(wow_user_runtime_current() == NULL);
    CHECK(compat_host_thread_unbind(&owner));
    compat_host_context_dispose(&owner);
    printf("WOW_USER_SESSION_BINDING errors=%ld child=%ld lifecycle=1 attach_rollback=1 terminal_retry=1\n",
        errors, child_bound);
    return errors ? 3 : 0;
}
