#include "wow_window_words_binding.h"
#include "wow_lifecycle_access.h"
#include "wow_user_private_access.h"
#include "../../support/wow_window_access_fixture_provider.h"
#include "wow_task_order_bindings.h"
#include <stdio.h>
typedef VOID (WINAPI *PFNW32ET)(VOID);

static unsigned errors, enters, leaves, native_calls;
static BOOL raise_native;
static unsigned unicode_calls;
static BOOL destroy_unicode;
#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr, \
    "FAIL line=%d error=%lu\n", __LINE__, GetLastError()); } } while (0)

/* Only the two typed guest probes can enter. Native calls, including
 * nested calls from those probes, must never request callback entry. */
static BOOL allow_guest;
static unsigned raw_enters, raw_leaves;
BOOL WINAPI wow_task_callback_enter(wow_task_callback_scope *scope)
{
    (void)scope;
    if (allow_guest) { ++raw_enters; return TRUE; }
    ++enters; SetLastError(ERROR_BUSY); return FALSE;
}
BOOL WINAPI wow_task_callback_leave(wow_task_callback_scope *scope)
{
    (void)scope;
    if (allow_guest) ++raw_leaves;
    else ++leaves;
    return TRUE;
}
static DWORD WINAPI guest_callback(HWND window, UINT message, UINT wp,
    LONG lp, DWORD procedure, PVOID words)
{
    (void)window; (void)message; (void)wp; (void)lp;
    (void)procedure; (void)words;
    CHECK(FALSE); return 0;
}
static LRESULT CALLBACK native_callback(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    CHECK(IsWindow(window) && message == WM_APP && wp == 7 && lp == 9);
    ++native_calls;
    if (raise_native) {
        wow_window_words_detach(window);
        RaiseException(0xe0447003u, 0, 0, NULL);
    }
    return 0x5678;
}

static WW *raw_words;
static HWND raw_window;
static DWORD raw_procedure;
static unsigned guest_calls;
static unsigned raw_native_calls;
static LRESULT CALLBACK raw_native(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    CHECK(IsWindow(window) && message == WM_USER + 7 && wp == 0x12344321u && lp == -17);
    ++raw_native_calls;
    return (LRESULT)0x89abcdefu;
}

static DWORD WINAPI raw_guest(HWND window, UINT message, UINT wp, LONG lp,
    DWORD procedure, PVOID words)
{
    DWORD previous = raw_words->state2;
    CHECK(window == raw_window && message == WM_USER + 7 && wp == 0x12344321u && lp == -17);
    CHECK(procedure == raw_procedure && words == raw_words);
    CHECK((DWORD)wow_user_call_window_procA(raw_native, window, message, wp, lp) == 0x89abcdefu);
    CHECK(raw_words->state2 == previous);
    ++raw_words->state2;
    ++guest_calls;
    return 0x76543210u;
}

static void verify_raw_dispatch(HWND window)
{
    wow_window_words_binding *binding = wow_window_words_acquire(window);
    wow_window_dispatch_target target = {0, raw_guest, TRUE};
    static const DWORD procedures[] = {0xc1234567u, 0xf2304567u};
    unsigned i;
    CHECK(binding != NULL);
    if (!binding) return;
    raw_window = window;
    raw_words = wow_window_words_value(binding);
    CHECK(!WOW_WINDOW_IS_GUEST_PROC(0x81234567u));
    CHECK((DWORD)wow_user_call_window_procA(raw_native, window, WM_USER + 7,
        0x12344321u, -17) == 0x89abcdefu);
    allow_guest = TRUE;
    for (i = 0; i < ARRAYSIZE(procedures); ++i) {
        LONG result = 0;
        raw_procedure = target.procedure = procedures[i];
        CHECK(wow_window_dispatch_immutable(window, WM_USER + 7, 0x12344321u,
            -17, &target, &result) && result == 0x76543210);
    }
    allow_guest = FALSE;
    CHECK(raw_enters == 2 && raw_leaves == 2 && guest_calls == 2 && raw_native_calls == 3);
    CHECK(raw_words->state2 == 2 && raw_words->style == (DWORD)GetWindowLongA(window, GWL_STYLE));
    wow_window_words_release(binding);
    raw_words = NULL;
    fprintf(stderr, "WOW_RAW_DISPATCH errors=%u guest=%u native=%u\n",
        errors, guest_calls, raw_native_calls);
}

static LRESULT CALLBACK unicode_callback(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    if (message == WM_SETTEXT) {
        CHECK(!lstrcmpW((LPCWSTR)lp, L"native CPD text"));
        ++unicode_calls;
        if (destroy_unicode) {
            wow_window_words_detach(window);
            CHECK(DestroyWindow(window));
        }
        return 0x3141;
    }
    return DefWindowProcW(window, message, wp, lp);
}

static void verify_callproc(void)
{
    WNDCLASSW wc = {0};
    WW words = {0};
    wow_window_dispatch_target target = {0};
    wow_window_words_binding *binding;
    DWORD token, current, previous;
    HWND window;
    unsigned old_enters = enters, old_leaves = leaves;
    wc.lpfnWndProc = unicode_callback;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"WOW native CallProc fixture";
    CHECK(RegisterClassW(&wc));
    window = CreateWindowExW(0, wc.lpszClassName, NULL, WS_POPUP,
        0, 0, 32, 32, NULL, NULL, wc.hInstance, NULL);
    CHECK(window != NULL);
    if (!window) return;
    token = (DWORD)GetWindowLongA(window, GWL_WNDPROC);
    /* Actual public USER A/W identity, not a fabricated FFFF value. */
    CHECK(HIWORD(token) == WNDPROC_HANDLE);
    target.procedure = token;
    target.callback = guest_callback;
    CHECK(wow_window_words_attach_target(window, &words, NULL, &target));
    CHECK(fixture_window_procedure_read(window, &current) && current == token);
    binding = wow_window_words_acquire(window);
    CHECK(binding != NULL);
    if (binding) {
        CHECK(!wow_window_words_cleanup_value(binding)->procedure_is_guest);
        wow_window_words_release(binding);
    }
    CHECK(SendMessageA(window, WM_SETTEXT, 0,
        (LPARAM)"native CPD text") == 0x3141);
    CHECK(unicode_calls == 1 && enters == old_enters && leaves == old_leaves);
    previous = (DWORD)SetWindowLongA(window, GWL_WNDPROC, (LONG)native_callback);
    CHECK(previous == token);
    CHECK(SendMessageA(window, WM_APP, 7, 9) == 0x5678);
    previous = (DWORD)SetWindowLongA(window, GWL_WNDPROC, (LONG)token);
    CHECK(previous == (DWORD)native_callback);
    CHECK(fixture_window_procedure_read(window, &current) && current == token);
    destroy_unicode = TRUE;
    CHECK(SendMessageA(window, WM_SETTEXT, 0,
        (LPARAM)"native CPD text") == 0x3141);
    CHECK(unicode_calls == 2 && !IsWindow(window));
    CHECK(enters == old_enters && leaves == old_leaves);
    CHECK(UnregisterClassW(wc.lpszClassName, wc.hInstance));
    fprintf(stderr, "WOW_NATIVE_CALLPROC token=%08lX calls=%u restored=1\n",
        token, unicode_calls);
}
int __cdecl main(void)
{
    WW words = {0};
    wow_window_dispatch_target guest = { WOW_WINDOW_PROC_TAG | 0x01234567u, guest_callback, TRUE };
    LONG result = 0;
    BOOL caught = FALSE;
    HWND window = CreateWindowExA(0, "STATIC", "", WS_POPUP,
        0, 0, 32, 32, NULL, NULL, GetModuleHandleA(NULL), NULL);
    if (!wow_window_access_bind(&wow_fixture_window_access_provider)) return 3;
    CHECK(window && wow_window_words_attach_target(window, &words, NULL, NULL));
    if (window) verify_raw_dispatch(window);
    result = wow_user_call_window_procA(native_callback, window, WM_APP, 7, 9);
    CHECK(result == 0x5678 && native_calls == 1 && !enters && !leaves);
    CHECK(!wow_window_dispatch_immutable(window, WM_APP, 7, 9, &guest, &result));
    CHECK(GetLastError() == ERROR_BUSY && enters == 1 && !leaves);
    raise_native = TRUE;
    __try {
        (void)wow_user_call_window_procA(native_callback, window, WM_APP, 7, 9);
    } __except (GetExceptionCode() == 0xe0447003u ?
            EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        caught = TRUE;
    }
    CHECK(caught && native_calls == 2 && enters == 1 && !leaves);
    CHECK(!wow_window_words_acquire(window));
    CHECK(DestroyWindow(window));
    raise_native = FALSE;
    verify_callproc();
    fprintf(stderr, "WOW_NATIVE_DISPATCH_GATE errors=%u native=%u guest-entry=%u\n",
        errors, native_calls, enters);
    return errors ? 1 : 0;
}
