#include <windows.h>
#include <stdio.h>
#include "wow_button_focus.h"
#include "wow_dialog_creation_binding.h"
#include "wow_user_native_call.h"
#include "wow_user_failure.h"

static unsigned failures, depth, calls, clicks, focuses, filters;
static BOOL busy, handled, reenter, destroy;
static HWND radio;
#define CHECK(x) do { if (!(x)) { ++failures; printf("FAIL line=%d\n", __LINE__); } } while (0)

HWND WINAPI wow_user_window_native_handle(HWND window) { return window; }
BOOL WINAPI wow_user_native_call_begin(wow_user_native_call *call, HWND window)
{
    (void)call;
    CHECK(IsWindow(window));
    if (busy) { SetLastError(ERROR_BUSY); return FALSE; }
    ++depth;
    ++calls;
    return TRUE;
}
BOOL WINAPI wow_user_native_call_end(wow_user_native_call *call)
{
    (void)call;
    CHECK(depth);
    --depth;
    return TRUE;
}
__declspec(noreturn) void WINAPI wow_user_native_call_failed(const char *site, DWORD error)
{
    printf("%s failed %lu\n", site, error);
    ExitProcess(1);
}

static LRESULT CALLBACK observer(int code, WPARAM wp, LPARAM lp)
{
    if (code >= 0 && lp) wow_button_focus_message((const CWPRETSTRUCT *)lp);
    return CallNextHookEx(NULL, code, wp, lp);
}

static LRESULT CALLBACK filter(int code, WPARAM wp, LPARAM lp)
{
    if (code == MSGF_DIALOGBOX && ((MSG *)lp)->message == WM_SYSCHAR) {
        ++filters;
        if (handled) return TRUE;
    }
    return CallNextHookEx(NULL, code, wp, lp);
}

static INT_PTR CALLBACK dialog(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    (void)window;
    if (message == WM_COMMAND && (HWND)lp == radio) {
        if (HIWORD(wp) == BN_CLICKED) ++clicks;
        if (HIWORD(wp) == BN_SETFOCUS) {
            ++focuses;
            if (reenter) SendMessageW(radio, BM_CLICK, 0, 0);
            if (destroy) DestroyWindow(radio);
        }
    }
    return FALSE;
}

static void exercise(BOOL modal, BOOL automatic, BOOL duplicate)
{
    static const struct { DLGTEMPLATE d; WORD tail[3]; } t = {{WS_POPUP,0,0,0,0,180,130},{0}};
    DWORD style = WS_CHILD | WS_VISIBLE | BS_NOTIFY | (automatic ? BS_AUTORADIOBUTTON : BS_RADIOBUTTON);
    HWND window = CreateDialogIndirectParamW(GetModuleHandleW(NULL), &t.d, NULL, dialog, 0);
    HWND start, sibling;
    MSG msg = {0};
    CHECK(window);
    if (!window) return;
    start = CreateWindowW(L"Button", L"Go", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0,0,60,24, window,(HMENU)1,NULL,NULL);
    radio = CreateWindowW(L"Button", L"&Alpha", style | WS_GROUP, 0,25,60,24, window,(HMENU)2,NULL,NULL);
    sibling = CreateWindowW(L"Button", duplicate ? L"&Able" : L"&Beta", style, 0,55,60,24, window,(HMENU)3,NULL,NULL);
    CHECK(start && radio && sibling);
    CHECK(GetNextDlgTabItem(window, NULL, FALSE) == start);
    CHECK(GetNextDlgGroupItem(window, radio, FALSE) == sibling);
    SetActiveWindow(window);
    SetFocus(start);
    CHECK(GetFocus() == start);
    msg.hwnd = start;
    msg.message = WM_SYSCHAR;
    msg.wParam = 'a';
    msg.lParam = 0x20000001;
    calls = clicks = focuses = filters = 0;
    if (modal) {
        /* USER32's modal loop uses native translation without the WOW entry. */
        CHECK(IsDialogMessageW(window, &msg));
        CHECK(!calls);
    } else {
        CHECK(!wow_dialog_messageW(window, NULL) && GetLastError() == ERROR_INVALID_PARAMETER);
        busy = TRUE;
        CHECK(!wow_dialog_messageA(window, &msg) && GetLastError() == ERROR_BUSY);
        busy = FALSE;
        CHECK(automatic ? wow_dialog_messageA(window, &msg) : wow_dialog_messageW(window, &msg));
        CHECK(calls == 1);
    }
    CHECK(!depth && filters == 1);
    if (handled) {
        CHECK(!focuses && !clicks && GetFocus() == start);
    } else if (destroy) {
        CHECK(focuses == 1 && !IsWindow(radio));
    } else {
        CHECK(GetFocus() == radio && focuses == 1);
        CHECK(clicks == (unsigned)(!duplicate + reenter));
        CHECK(!(GetWindowWord(radio, 0) & 0x80));
        CHECK(SendMessageW(radio, BM_GETCHECK, 0, 0) == (automatic && clicks != 0));
    }
    CHECK(DestroyWindow(sibling));
    CHECK(!GetNextDlgTabItem(sibling, start, FALSE));
    CHECK(!GetNextDlgTabItem(window, sibling, FALSE));
    CHECK(!GetNextDlgGroupItem(sibling, start, FALSE));
    CHECK(!GetNextDlgGroupItem(window, sibling, FALSE));
    CHECK(DestroyWindow(window));
}

int main(void)
{
    HHOOK ret = SetWindowsHookExW(WH_CALLWNDPROCRET, observer, NULL, GetCurrentThreadId());
    HHOOK guest = SetWindowsHookExW(WH_MSGFILTER, filter, NULL, GetCurrentThreadId());
    CHECK(ret && guest);
    for (unsigned i = 0; i < 16; ++i) {
        reenter = !!(i & 8);
        exercise(!!(i & 4), !!(i & 2), !!(i & 1));
    }
    reenter = FALSE;
    handled = TRUE;
    exercise(TRUE, FALSE, FALSE);
    handled = FALSE;
    destroy = TRUE;
    exercise(FALSE, TRUE, FALSE);
    CHECK(UnhookWindowsHookEx(guest));
    CHECK(UnhookWindowsHookEx(ret));
    printf("dialog-keyboard-entry failures=%u\n", failures);
    return failures ? 1 : 0;
}
