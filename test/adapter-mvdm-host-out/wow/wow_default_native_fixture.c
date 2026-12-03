#include "wow_default_window_bindings.h"
#include "wow_user_client_view_layout.h"
#include "wow_user_borrow_scope.h"
#include "wow_user_task_lifecycle.h"
#include "wow_window_access_provider.h"
#include <stdio.h>

/* The selected receive binding uses a real owned HWND for native hit testing. */
static int failures, calls;
static BOOL expected_ansi;
static BOOL deny_borrow, deny_entry, in_native;
static unsigned borrows, enter_attempts, enters, leaves;
static DWORD native_error;
static PWND hit_state;
#define CHECK(x) do { if (!(x)) { ++failures; printf("FAIL %d: %s\n", __LINE__, #x); } } while (0)

static HWND WINAPI fixture_window_handle(PWND state)
{
    CHECK(state == hit_state);
    return state->head.h;
}

static const wow_window_access_provider fixture_access = {
    NULL, NULL, NULL, NULL, fixture_window_handle, FNID_DEFWINDOWPROC
};

const wow_window_access_provider *WINAPI wow_window_access_current(void)
{
    return &fixture_access;
}

wow_window_words_binding *WINAPI wow_user_borrow_client_state(HWND w,PWND state)
{
    CHECK(state==hit_state && w==state->head.h);
    ++borrows;
    if(deny_borrow){SetLastError(ERROR_INVALID_STATE);return NULL;}
    return (wow_window_words_binding *)(ULONG_PTR)1;
}
BOOL WINAPI wow_user_native_call_begin(wow_user_native_call *call,HWND w)
{
    (void)call;CHECK(w==hit_state->head.h && !in_native);
    ++enter_attempts;
    if(deny_entry){SetLastError(ERROR_INVALID_STATE);return FALSE;}
    ++enters;in_native=TRUE;return TRUE;
}
BOOL WINAPI wow_user_native_call_end(wow_user_native_call *call)
{
    (void)call;
    native_error = GetLastError();
    CHECK(in_native);
    ++leaves;
    in_native = FALSE;
    SetLastError(native_error ^ 1u);
    return TRUE;
}
void WINAPI wow_user_native_call_failed(const char *where,DWORD error)
{ (void)where;(void)error;CHECK(FALSE);ExitProcess(2); }

static void verify_hit_boundary(void)
{
    WND state = {0};
    RECT rect;
    LONG point;
    LRESULT expected;
    HWND w=CreateWindowExW(0,L"STATIC",L"hit fixture",WS_OVERLAPPEDWINDOW,
        20,20,160,120,NULL,NULL,GetModuleHandleW(NULL),NULL);
    CHECK(w!=NULL);if(!w)return;
    state.head.h=w;hit_state=&state;
    if (!GetWindowRect(w, &rect)) {
        CHECK(FALSE);
        DestroyWindow(w);
        hit_state = NULL;
        return;
    }
    point = MAKELONG(rect.left + 1, rect.top + 1);
    expected = DefWindowProcW(w, WM_NCHITTEST, 0, point);
    SetLastError(0x4473);
    CHECK(wow_default_find_nc_hit(&state, point) == expected);
    CHECK(GetLastError() == native_error);
    CHECK(borrows == 1 && enter_attempts == 1 && enters == 1 && leaves == 1 && !in_native);

    deny_borrow = TRUE;
    CHECK(wow_default_find_nc_hit(&state, point) == HTERROR);
    CHECK(GetLastError() == ERROR_INVALID_STATE);
    CHECK(borrows == 2 && enter_attempts == 1 && enters == 1 && leaves == 1 && !in_native);

    deny_borrow = FALSE;
    deny_entry = TRUE;
    CHECK(wow_default_find_nc_hit(&state, point) == HTERROR);
    CHECK(GetLastError() == ERROR_INVALID_STATE);
    CHECK(borrows == 3 && enter_attempts == 2 && enters == 1 && leaves == 1 && !in_native);

    CHECK(wow_default_find_nc_hit(NULL, point) == HTERROR);
    CHECK(GetLastError() == ERROR_INVALID_WINDOW_HANDLE);
    CHECK(borrows == 3 && enter_attempts == 2 && enters == 1 && leaves == 1);
    CHECK(DestroyWindow(w));hit_state=NULL;
}

static LRESULT dispatch(HWND window, UINT message, WPARAM wp, LPARAM lp, BOOL ansi)
{
    CHECK(window == (HWND)(ULONG_PTR)0x1234);
    CHECK(message == WM_SETTEXT && wp == 73 && lp == 91);
    CHECK(ansi == expected_ansi && GetLastError() == 456);
    ++calls;
    SetLastError(789);
    return -123;
}
LRESULT WINAPI wow_native_DefWindowProcA(HWND w, UINT m, WPARAM p, LPARAM l)
{ return dispatch(w, m, p, l, TRUE); }
LRESULT WINAPI wow_native_DefWindowProcW(HWND w, UINT m, WPARAM p, LPARAM l)
{ return dispatch(w, m, p, l, FALSE); }

int main(void)
{
    HWND window = (HWND)(ULONG_PTR)0x1234;
    unsigned i;
    for (i = 0; i != 2; ++i) {
        expected_ansi = i == 0;
        SetLastError(456);
        CHECK(wow_default_CsSendMessage(window, WM_SETTEXT, 73, 91,
            0, FNID_DEFWINDOWPROC, expected_ansi) == -123);
        CHECK(GetLastError() == 789);
    }
    CHECK(!wow_default_CsSendMessage(window, WM_SETTEXT, 73, 91,
        1, FNID_DEFWINDOWPROC, TRUE));
    CHECK(GetLastError() == ERROR_NOT_SUPPORTED);
    CHECK(!wow_default_CsSendMessage(window, WM_SETTEXT, 73, 91,
        0, FNID_DEFWINDOWPROC + 1, FALSE));
    CHECK(GetLastError() == ERROR_NOT_SUPPORTED && calls == 2);
    verify_hit_boundary();
    printf("default_native_failures=%d\n", failures);
    return failures != 0;
}
