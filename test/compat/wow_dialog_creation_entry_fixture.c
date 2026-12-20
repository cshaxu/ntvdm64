#include "wow_dialog_creation_binding.h"
#include "wow_dialog_flags.h"
#include "wow_user_task_lifecycle.h"
#include "wow_user_borrow_scope.h"
#include "wow_user_object_bindings.h"
#include "compat/include/wow32_provider_private.h"
#include <stdio.h>
#include "wow_user_registration_state.h"

/* Actual thin entry, with window creator/task/borrow transport doubles.
 * Tests exact forwarding and scope restoration, not template parsing,
 * native HWNDs, original allocation/rollback or guest callback behavior. */
static wow_user_runtime_thread runtime;
static wow_task_order_thread thread;
static wow_task_order_process process;
static wow_user_object_table objects;
static DLGTEMPLATE resource;
static unsigned errors, tasks, borrows, calls, modal_calls;
static BOOL reject_task, reject_borrow, fail_create, raise_create;
static UINT expected_flags;
#define EXCEPTION_CODE ((DWORD)0xe0447303)
#define CHECK(c) do { if (!(c)) { ++errors; printf("FAIL line=%d\n", __LINE__); } } while (0)
static INT_PTR CALLBACK procedure(HWND w, UINT m, WPARAM wp, LPARAM lp)
{ (void)w; (void)m; (void)wp; (void)lp; CHECK(FALSE); return 0; }
wow_user_runtime_thread *WINAPI wow_user_runtime_current(void) { return &runtime; }
BOOL WINAPI wow_task_callback_enter(wow_task_callback_scope *scope)
{
    (void)scope;
    if (reject_task) { SetLastError(ERROR_BUSY); return FALSE; }
    ++tasks; return TRUE;
}
BOOL WINAPI wow_task_callback_leave(wow_task_callback_scope *scope)
{ (void)scope; CHECK(tasks); --tasks; return TRUE; }
BOOL WINAPI wow_user_borrow_enter(wow_user_borrow_scope *scope)
{
    (void)scope;
    if (reject_borrow) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return FALSE; }
    ++borrows; return TRUE;
}
VOID WINAPI wow_user_borrow_leave_required(wow_user_borrow_scope *scope)
{ (void)scope; CHECK(borrows); --borrows; }
INT_PTR WINAPI wow_window_create_dialog(wow_dialog_request *request)
{
    CHECK(tasks == 1 && borrows == 1);
    CHECK(request->module == (HANDLE)0x1235 && request->resource == &resource);
    CHECK(request->owner == (HWND)0x2468 && request->procedure == procedure);
    CHECK(request->parameter == 0x76543210 && request->flags == expected_flags);
    if (request->modal) ++modal_calls; else ++calls;
    if (raise_create) RaiseException(EXCEPTION_CODE, 0, 0, NULL);
    SetLastError(fail_create ? ERROR_INVALID_DATA : 0x4473);
    if (request->modal) return fail_create ? -1 : 49;
    return fail_create ? 0 : 0x3456;
}
static HWND create(void)
{
    return wow_user_server_create_dialog((HANDLE)0x1235, &resource,
        sizeof(resource), (HWND)0x2468, procedure, 0x76543210, expected_flags);
}
static int create_modal(void)
{
    return wow_user_dialog_box_indirect_param((HINSTANCE)0x1235,
        (LPCDLGTEMPLATEW)&resource, (HWND)0x2468, procedure, 0x76543210,
        expected_flags);
}
static wow_user_task_lifecycle lifecycle;
static unsigned dialog_calls;
static BOOL reject_ds;
wow_user_task_lifecycle *WINAPI wow_user_registered_lifecycle(void)
{
    return &lifecycle;
}
static WORD WINAPI allocate_dialog_ds(UINT flags, DWORD bytes)
{
    ++dialog_calls;
    CHECK(flags == (GHND | GMEM_SHARE) && bytes == 256);
    SetLastError(44731);
    return reject_ds ? 0 : 0x4321;
}
static VOID WINAPI free_dialog_ds(WORD memory)
{
    ++dialog_calls;
    CHECK(memory == 0x4321);
    SetLastError(44732);
}
/* wow_shared_user_abi.h selects WINAPI for the CCPU callback table. */
static VOID WINAPI initialize_dialog(HWND window)
{
    ++dialog_calls;
    CHECK(window == (HWND)(ULONG_PTR)0x1234);
    SetLastError(44733);
}
static void exercise_dialog_callbacks(void)
{
    HANDLE memory;
    lifecycle.callbacks.allocate16 = allocate_dialog_ds;
    lifecycle.callbacks.free16 = free_dialog_ds;
    lifecycle.callbacks.announce_dialog = initialize_dialog;
    wow_dialog_release_ds(NULL);
    CHECK(dialog_calls == 0);
    reject_ds = FALSE;
    memory = wow_dialog_allocate_ds();
    CHECK((ULONG_PTR)memory == 0x4321 && GetLastError() == 44731);
    wow_dialog_release_ds(memory);
    CHECK(GetLastError() == 44732);
    /* Original ReleaseEditDS passes LOWORD, not a native HGLOBAL/pointer. */
    wow_dialog_release_ds((HANDLE)(ULONG_PTR)0x98764321);
    CHECK(GetLastError() == 44732);
    wow_dialog_announce((HWND)(ULONG_PTR)0x1234);
    CHECK(GetLastError() == 44733);
    reject_ds = TRUE;
    CHECK(wow_dialog_allocate_ds() == NULL && GetLastError() == 44731);
    wow_dialog_announce((HWND)(ULONG_PTR)0x1234);
    CHECK(GetLastError() == 44733 && dialog_calls == 6);
}

int __cdecl main(void)
{
    unsigned before, ansi;
    runtime.thread = &thread; thread.ppi = &process; process.objects = &objects;
    for (ansi = 0; ansi != 2; ++ansi) {
        expected_flags = SCDLG_CLIENT | SCDLG_16BIT | SCDLG_NOREVALIDATE |
            (ansi ? SCDLG_ANSI : 0);
        CHECK(create() == (HWND)0x3456 && GetLastError() == 0x4473);
        CHECK(!tasks && !borrows);
    }
    expected_flags = SCDLG_ANSI;
    CHECK(create_modal() == 49 && GetLastError() == 0x4473);
    CHECK(modal_calls == 1 && !tasks && !borrows);
    fail_create = TRUE;
    CHECK(create_modal() == -1 && GetLastError() == ERROR_INVALID_DATA);
    CHECK(modal_calls == 2 && !tasks && !borrows);
    CHECK(!create() && GetLastError() == ERROR_INVALID_DATA);
    fail_create = FALSE; raise_create = TRUE;
    __try { (void)create(); CHECK(FALSE); }
    __except (GetExceptionCode() == EXCEPTION_CODE ?
        EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { }
    raise_create = FALSE; CHECK(!tasks && !borrows);
    before = calls; reject_task = TRUE;
    CHECK(!create() && GetLastError() == ERROR_BUSY);
    reject_task = FALSE; reject_borrow = TRUE;
    CHECK(!create() && GetLastError() == ERROR_NOT_ENOUGH_MEMORY);
    reject_borrow = FALSE; thread.TIF_flags = WOW_TASK_TIF_INCLEANUP;
    CHECK(!create() && GetLastError() == ERROR_INVALID_STATE);
    thread.TIF_flags = 0; expected_flags = 0x80000000;
    CHECK(!create() && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK(calls == before && !tasks && !borrows);
    expected_flags = SCDLG_CLIENT;
    CHECK(!wow_user_server_create_dialog(NULL, &resource, sizeof(resource) - 1,
        NULL, procedure, 0, expected_flags) && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK(calls == before && !tasks && !borrows);
    exercise_dialog_callbacks();
    printf("dialog-creation-entry failures=%u\n", errors);
    return errors ? 1 : 0;
}
