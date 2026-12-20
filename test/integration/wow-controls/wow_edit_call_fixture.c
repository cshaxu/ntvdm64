#include "wow_edit_call_bindings.h"
#include "wow_native_controls.h"
#include "wow_control_extent_bindings.h"
#include "wow_user_task_lifecycle.h"
#include "wow_user_client_view_layout.h"
#include <stdio.h>

/* Link the actual FillWindow adapter with these transport doubles. This
 * tests its call lifetime, not native drawing, WOW scheduling or the guest.
 * Execute only with the completed EDIT dependency group's background suite. */
static unsigned begins, leaves, native_calls, depth;
static BOOL reject_begin, reject_end, native_failure, nested, raise_native;
static HWND receiver_seen;
static int failures;
static wow_user_runtime_thread runtime;
static wow_task_order_thread task;
static wow_task_order_entry task_entry;
static wow_task_client_info client;
#define CHECK(x) do { if (!(x)) { \
    printf("FAIL line %d: %s\n", __LINE__, #x); ++failures; } } while (0)
#define BRUSH_WINDOW ((HWND)(ULONG_PTR)0x101)
#define PAINT_WINDOW ((HWND)(ULONG_PTR)0x202)
#define PAINT_DC ((HDC)(ULONG_PTR)0x303)
#define PAINT_BRUSH ((HBRUSH)(ULONG_PTR)6)
#define TEST_EXCEPTION ((DWORD)0xE0424473)
wow_user_runtime_thread *WINAPI wow_user_runtime_current(void) { return &runtime; }
__declspec(noreturn) void WINAPI wow_user_native_call_failed(const char *stage, DWORD error)
{
    (void)stage;
    CHECK(error == ERROR_INVALID_STATE);
    RaiseException(TEST_EXCEPTION, 0, 0, NULL);
    ExitProcess(99); /* A fixture must never continue a rejected invariant. */
}

BOOL WINAPI wow_user_native_call_begin(wow_user_native_call *call, HWND receiver)
{
    ++begins;
    receiver_seen = receiver;
    ZeroMemory(call, sizeof(*call));
    if (reject_begin) { SetLastError(701); return FALSE; }
    ++depth;
    SetLastError(702); /* Bookkeeping must not replace native entry error. */
    return TRUE;
}

BOOL WINAPI wow_user_native_call_end(wow_user_native_call *call)
{
    (void)call;
    CHECK(depth > 0);
    --depth;
    ++leaves;
    SetLastError(reject_end ? 703 : 704);
    return !reject_end;
}

BOOL WINAPI wow_edit_native_NtUserFillWindow(HWND brush, HWND paint,
    HDC dc, HBRUSH color)
{
    ++native_calls;
    CHECK(depth > 0 && GetLastError() == 456);
    CHECK(brush == BRUSH_WINDOW || brush == NULL);
    CHECK(paint == PAINT_WINDOW && dc == PAINT_DC && color == PAINT_BRUSH);
    if (nested && depth == 1) {
        CHECK(wow_edit_FillWindow(NULL, paint, dc, color));
        CHECK(depth == 1 && GetLastError() == 705);
    }
    SetLastError(705);
    if (raise_native) RaiseException(TEST_EXCEPTION, 0, 0, NULL);
    return !native_failure;
}

static BOOL invoke(HWND brush)
{
    SetLastError(456);
    return wow_edit_FillWindow(brush, PAINT_WINDOW, PAINT_DC, PAINT_BRUSH);
}

static BOOL WINAPI fixture_fnid(HWND window, WORD fnid)
{
    if (window != (HWND)(ULONG_PTR)0x1234 || fnid != 0x123) return FALSE;
    SetLastError(457);
    return TRUE;
}

int main(void)
{
    unsigned old_begins, old_leaves, old_calls;
    BOOL caught = FALSE;
    CHECK(wow_control_fnid_bind(fixture_fnid));
    CHECK(wow_control_set_fnid((HWND)(ULONG_PTR)0x1234, 0x123));
    CHECK(GetLastError() == 457);
    SetLastError(456);
    CHECK(wow_control_extent_bind(wow_control_registered_extent));
    CHECK(wow_edit_control_extent(FNID_EDIT) == sizeof(WND) + 6);
    CHECK(GetLastError() == 456);
    CHECK(wow_edit_control_extent(FNID_EDIT | FNID_CLEANEDUP_BIT) == sizeof(WND) + 6);
    __try { (void)wow_edit_control_extent(0); }
    __except (GetExceptionCode() == TEST_EXCEPTION ?
            EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { caught = TRUE; }
    CHECK(caught);
    caught = FALSE;
    runtime.thread = &task;
    task.ptdb = &task_entry;
    task.pClientInfo = &client;
    task.dwExpWinVer = 0x030a; /* Not the field used by original GetAppVer. */
    client.dwExpWinVer = 0x12340400;
    SetLastError(456);
    CHECK(wow_edit_client_info() == &client && GetLastError() == 456);
    CHECK(wow_edit_client_info()->dwExpWinVer == 0x12340400);
    client.dwExpWinVer = 0x5678030a;
    CHECK(wow_edit_client_info()->dwExpWinVer == 0x5678030a);
    CHECK(wow_edit_client_info()->dwExpWinVer == 0x5678030a);
    CHECK(invoke(BRUSH_WINDOW));
    CHECK(receiver_seen == BRUSH_WINDOW && GetLastError() == 705);
    CHECK(invoke(NULL));
    CHECK(receiver_seen == PAINT_WINDOW && GetLastError() == 705);
    CHECK(begins == 2 && leaves == 2 && native_calls == 2 && depth == 0);

    old_begins = begins;
    SetLastError(456);
    CHECK(!wow_edit_FillWindow(BRUSH_WINDOW, PAINT_WINDOW, NULL, PAINT_BRUSH));
    CHECK(GetLastError() == 456 && begins == old_begins);
    reject_begin = TRUE;
    CHECK(!invoke(BRUSH_WINDOW));
    CHECK(GetLastError() == 701 && leaves == 2 && native_calls == 2 && depth == 0);
    reject_begin = FALSE;

    native_failure = TRUE;
    CHECK(!invoke(BRUSH_WINDOW));
    CHECK(GetLastError() == 705 && depth == 0 && leaves == 3);
    native_failure = FALSE;
    reject_end = TRUE;
    CHECK(!invoke(BRUSH_WINDOW));
    CHECK(GetLastError() == 703 && depth == 0);
    reject_end = FALSE;

    old_leaves = leaves;
    old_calls = native_calls;
    nested = TRUE;
    CHECK(invoke(BRUSH_WINDOW));
    CHECK(GetLastError() == 705 && leaves == old_leaves + 2 &&
        native_calls == old_calls + 2 && depth == 0);
    nested = FALSE;

    old_leaves = leaves;
    raise_native = TRUE;
    __try { (void)invoke(BRUSH_WINDOW); }
    __except (GetExceptionCode() == TEST_EXCEPTION ?
            EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        caught = TRUE;
    }
    CHECK(caught && leaves == old_leaves + 1 && depth == 0 && GetLastError() == 705);
    caught = FALSE;
    task.pClientInfo = NULL;
    __try { (void)wow_edit_client_info(); }
    __except (GetExceptionCode() == TEST_EXCEPTION ?
            EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        caught = TRUE;
    }
    CHECK(caught);
    /* Original usercli.h CBEDITEXTRA is six, not a single pointer word. */
    CHECK(wow_edit_control_extent(FNID_EDIT) == sizeof(WND) + 6);
    printf("edit_call_failures=%d\n", failures);
    return failures != 0;
}
