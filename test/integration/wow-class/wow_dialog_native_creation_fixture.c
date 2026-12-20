#include "wow_user_task_lifecycle.h"
#include "wow_user_client_view_layout.h"
#include <stdio.h>
#include <string.h>

/* Supplemental real-native dependency test, staged with the S3 group.
 * Hidden, independently authored windows only. Does not prove WOW enrollment,
 * guest callbacks, dialog DS or the original creator/default manager. */
static unsigned failures, nc_creates, creates, destroys;
static void *expected_parameter;
static HWND seen_window;
static unsigned focus_notifications;
static const WCHAR class_name[] = L"T447.OriginalDialog.NativeCreation";
#define CHECK(condition) do { if (!(condition)) { ++failures; \
    fprintf(stderr, "FAIL line %d: %s error=%lu\n", __LINE__, #condition, GetLastError()); \
} } while (0)

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wp, LPARAM lp)
{
    if (message == WM_ACTIVATE || message == WM_SETFOCUS ||
            message == WM_KILLFOCUS || message == WM_NCACTIVATE)
        ++focus_notifications;
    if (message == WM_NCCREATE) {
        CREATESTRUCTW *request = (CREATESTRUCTW *)lp;
        ++nc_creates; seen_window = window;
        CHECK(request->lpCreateParams == expected_parameter);
    }
    if (message == WM_CREATE) ++creates;
    if (message == WM_NCDESTROY) ++destroys;
    return DefWindowProcW(window, message, wp, lp);
}

static void run_creation(ATOM atom, HINSTANCE module, BOOL ansi_creator)
{
    CHAR narrow_text[] = { 'A', 'B', 0, 'X', 'Y', 0 };
    WCHAR observed[32] = {0};
    HWND window;
    int parameter = 42;
    nc_creates = creates = destroys = 0; seen_window = NULL;
    expected_parameter = &parameter;
    window = ansi_creator ?
            CreateWindowExA(0, (LPCSTR)(ULONG_PTR)atom, narrow_text, WS_OVERLAPPED,
                10, 10, 120, 80, NULL, NULL, module, &parameter) :
            CreateWindowExW(0, (LPCWSTR)(ULONG_PTR)atom, L"AB", WS_OVERLAPPED,
                10, 10, 120, 80, NULL, NULL, module, &parameter);
    CHECK(window != NULL);
    if (!window) return;
    CHECK(window == seen_window && nc_creates == 1 && creates == 1);
    CHECK(!IsWindowVisible(window));
    CHECK(GetWindowTextW(window, observed, ARRAYSIZE(observed)) == 2);
    CHECK(observed[0] == L'A' && observed[1] == L'B' && observed[2] == 0);
    CHECK((GetWindowLongW(window, GWL_EXSTYLE) & WS_EX_ANSICREATOR) == 0);
    CHECK(SendMessageW(window, WM_NOTIFYFORMAT, 0, NF_QUERY) ==
        (ansi_creator ? NFR_ANSI : NFR_UNICODE));
    focus_notifications = 0;
    SetActiveWindow(window);
    SetFocus(window);
    CHECK(GetActiveWindow() == window && GetFocus() == window);
    CHECK(focus_notifications > 0);
    focus_notifications = 0;
    CHECK(DestroyWindow(window));
    CHECK(GetActiveWindow() != window && GetFocus() != window);
    CHECK(focus_notifications == 0);
    CHECK(destroys == 1 && !IsWindow(window));
}

int __cdecl wow_dialog_native_creation_fixture(void)
{
    HINSTANCE module = GetModuleHandleW(NULL);
    WNDCLASSEXW registration = {sizeof(registration)};
    ATOM atom;
    registration.lpfnWndProc = window_proc;
    registration.hInstance = module;
    registration.lpszClassName = class_name;
    atom = RegisterClassExW(&registration);
    if (!atom) {
        fprintf(stderr, "native_dialog_registration_failed=%lu\n", GetLastError());
        return 3;
    }
    run_creation(atom, module, FALSE);
    run_creation(atom, module, TRUE);
    CHECK(UnregisterClassW((LPCWSTR)(ULONG_PTR)atom, module));
    fprintf(stderr, "native_dialog_creation_failures=%u\n", failures);
    return failures != 0;
}
