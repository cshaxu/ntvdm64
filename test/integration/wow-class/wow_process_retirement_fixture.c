#include "wow_user_client_view_layout.h"
#include "wow_lifecycle_access.h"
#include "wow_task_environment_fixture_provider.h"
#include "ntvdm-exe/session/session.h"
#include "wow_user_task_lifecycle.h"
#include "compat/include/wow_user_session_binding.h"
#include "wow_standard_class_bindings.h"
#include <stdio.h>
#include <string.h>

static unsigned errors;
static ULONG shared_metadata;
ULONG __cdecl mvdm_softpc_wow_page_domain_window_handle(WORD index)
{
    return index == 2 ? shared_metadata : 0;
}
#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr, "FAIL line=%d error=%lu\n", __LINE__, GetLastError()); } } while (0)
static void WINAPI end_task(void) {}

/* Original walias.c's private, x86 table ABI. Change only this fixture's
 * process-local descriptor while initialization is unpublished. This makes
 * native lookup fail after BUTTON was imported, without a production fault
 * switch or any modification of guest memory/native registrations. */
typedef struct {
    LPSTR name;
    ATOM atom;
    WNDPROC procedure;
    INT ordinal;
    DWORD guest_procedure;
} fixture_standard_class;
extern fixture_standard_class stdClasses[];
C_ASSERT(sizeof(fixture_standard_class) == 20);

static void verify_startup_rollback(wow_user_task_lifecycle *lifecycle,
    wow_user_runtime *runtime,
    const wow_user_task_lifecycle_callbacks *callbacks)
{
    LPSTR saved_name = stdClasses[3].name; /* WOWCLASS_COMBOBOX */
    DWORD error = ERROR_SUCCESS;
    BOOL result = TRUE;
    wow_cleanup_shared shared, previous;
    wow_cleanup_context cleanup = {0};
    FillMemory(&shared, sizeof(shared), 0x5a);
    previous = shared;
    cleanup.shared = &shared;
    cleanup.scroll_proc = (PROC)DefWindowProcA;
    __try {
        stdClasses[3].name = "T447_Missing_Standard_Class";
        result = wow_user_task_lifecycle_initialize(lifecycle, runtime, callbacks);
        error = GetLastError();
        CHECK(!wow_standard_classes_bind_cleanup(&cleanup));
        CHECK(memcmp(&shared, &previous, sizeof(shared)) == 0);
        CHECK(cleanup.scroll_proc == (PROC)DefWindowProcA);
    } __finally {
        stdClasses[3].name = saved_name;
    }
    CHECK(!result && error != ERROR_SUCCESS);
    CHECK(!lifecycle->initialized && !lifecycle->objects);
    CHECK(!lifecycle->process.objects);
    CHECK(!lifecycle->classes.pclsPublicList);
    CHECK(!lifecycle->classes.pclsPrivateList && !lifecycle->classes.system_classes);
    CHECK(!runtime->lifecycle);
}

int __cdecl main(void)
{
    session owner;
    wow_user_runtime runtime = WOW_USER_RUNTIME_INITIALIZER;
    wow_user_session_binding registration = {0};
    wow_user_task_lifecycle lifecycle = {0};
    wow_user_task_lifecycle_callbacks callbacks = {0};
    wow_class_lookup_entry unfinished_class = {0};
    wow_class_lookup_entry *public_classes;
    wow_class_lookup_entry *entry;
    unsigned standard_count = 0;
    HANDLE event = CreateEventW(NULL, FALSE, FALSE, NULL), duplicate;
    DWORD flags;
    WNDCLASSEXA control = {sizeof(control)};
    CHECK(wow_fixture_bind_task_environment());
    CHECK(event != NULL);
    session_initialize(&owner, 44702u);
    CHECK(session_activate(&owner));
    CHECK(session_thread_bind_owned(&owner, SESSION_THREAD_BINDING_SOFTPC_ENTRY));
    CHECK(wow_user_session_attach(&registration, &owner.host_context, &runtime));
    verify_startup_rollback(&lifecycle, &runtime, &callbacks);
    /* The same owner/runtime must remain usable after partial startup fails. */
    CHECK(wow_user_task_lifecycle_initialize(&lifecycle, &runtime, &callbacks));
    CHECK(lifecycle.classes.pclsPublicList != NULL);
    /* Exercise the original message-handle policy separately from strict
     * ownership lookup. Sentinel rows carry no native object or allocation. */
    CHECK(wow_user_full_handle(lifecycle.objects, 0) == 0);
    CHECK(wow_user_full_handle(lifecycle.objects, 0xffff) == 0xffff);
    CHECK(wow_user_full_handle(lifecycle.objects, 2) == 2);
    shared_metadata = 0x45670002u;
    CHECK(wow_user_full_handle(lifecycle.objects, 2) == 0x45670002u);
    CHECK(!wow_user_window_full_handle(lifecycle.objects, 2));
    CHECK(lifecycle.objects->entries[2].bType == TYPE_FREE);
    shared_metadata = 0;
    CHECK(wow_user_full_handle(lifecycle.objects, 2) == 2);
    public_classes = lifecycle.classes.pclsPublicList;
    for (entry = public_classes; entry; entry = entry->next) {
        CHECK(entry->fnid && !entry->hTaskWow);
        CHECK(wow_class_words_native_registration((wow_class_words_binding *)entry));
        ++standard_count;
    }
    CHECK(standard_count == 9);
    CHECK(!wow_standard_classes_prepare(&lifecycle.classes, NULL));
    CHECK(GetLastError() == ERROR_INVALID_STATE);
    CHECK(runtime.lifecycle == &lifecycle && runtime.lifecycle_ops);
    CHECK(wow_user_task_lifecycle_register(&lifecycle, end_task, event));
    duplicate = lifecycle.process.pwpi->pEventWowExec;
    CHECK(duplicate != event && GetHandleInformation(duplicate, &flags));
    CHECK(wow_user_task_lifecycle_init(&lifecycle, 0x0400, 0, 0, "RETIRE.EXE", NULL, 0x80000000u | (0x1234), 0, 0, 0, 0, 1, 1));
    CHECK(!wow_user_task_lifecycle_dispose(&lifecycle));
    CHECK(GetLastError() == ERROR_BUSY && lifecycle.desktop.PtiList.Flink != &lifecycle.desktop.PtiList);

    /* A live object must not disappear with the table. No native object is
     * invented here: this sentinel tests the last-owner refusal separately
     * from original task cleanup, already exercised by retirement below. */
    CHECK(wow_user_task_lifecycle_unbind(wow_user_runtime_current()));
    CHECK(lifecycle.desktop.PtiList.Flink == &lifecycle.desktop.PtiList);
    lifecycle.objects->last_handle = 2;
    lifecycle.objects->entries[2].bType = TYPE_MENU;
    CHECK(!wow_user_session_detach(&registration));
    CHECK(GetLastError() == ERROR_BUSY && registration.registered);
    CHECK(lifecycle.classes.pclsPublicList == public_classes);
    CHECK(lifecycle.objects && GetHandleInformation(duplicate, &flags));
    ZeroMemory(&lifecycle.objects->entries[2], sizeof(lifecycle.objects->entries[2]));
    lifecycle.classes.pclsPrivateList = &unfinished_class;
    CHECK(!wow_user_session_detach(&registration));
    CHECK(GetLastError() == ERROR_BUSY && lifecycle.initialized);
    CHECK(lifecycle.classes.pclsPrivateList == &unfinished_class);
    CHECK(lifecycle.classes.pclsPublicList == public_classes);
    lifecycle.classes.pclsPrivateList = NULL;
    ++public_classes->cWndReferenceCount;
    CHECK(!wow_user_session_detach(&registration));
    CHECK(GetLastError() == ERROR_BUSY && registration.registered);
    CHECK(lifecycle.classes.pclsPublicList == public_classes);
    --public_classes->cWndReferenceCount;

    /* Startup now owns the borrowed control metadata. Last-owner disposal
     * must release it without unregistering USER's native controls. */
    CHECK(wow_user_session_detach(&registration));
    CHECK(!registration.registered && !lifecycle.initialized && !lifecycle.objects);
    CHECK(!runtime.lifecycle);
    CHECK(!GetHandleInformation(duplicate, &flags));
    CHECK(GetLastError() == ERROR_INVALID_HANDLE);
    CHECK(GetHandleInformation(event, &flags));
    CHECK(GetClassInfoExA(NULL, "BUTTON", &control));
    CHECK(!owner.host_context.threads.hook_count && !wow_user_runtime_current());
    CHECK(session_thread_unbind(&owner));
    CHECK(session_dispose(&owner));
    CHECK(CloseHandle(event));
    fprintf(stderr, "WOW_PROCESS_RETIREMENT errors=%u startup-rollback/cleanup-atomic/task/object/class/refusal/retry/event/native checked\n", errors);
    return errors ? 1 : 0;
}
