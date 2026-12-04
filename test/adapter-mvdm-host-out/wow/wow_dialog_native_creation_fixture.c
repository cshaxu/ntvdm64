#include "wow_dialog_native_bindings.h"
#include "wow_dialog_context_bindings.h"
#include "wow_user_task_lifecycle.h"
#include "wow_edit_entry_bindings.h"
#include "wow_edit_native_bindings.h"
#include "wow_native_text_descriptor.h"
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
    LARGE_STRING title = {0};
    LARGE_STRING *guarded_title;
    wow_native_text_descriptor converted;
    SYSTEM_INFO system;
    BYTE *pages;
    DWORD old_protection, error;
    WCHAR observed[32] = {0};
    HWND window;
    int parameter = 42;
    nc_creates = creates = destroys = 0; seen_window = NULL;
    expected_parameter = &parameter;
    RtlInitLargeAnsiString((PLARGE_ANSI_STRING)&title, narrow_text, (UINT)-1);
    CHECK(title.Length == 2 && title.MaximumLength == 3 && title.bAnsi);
    GetSystemInfo(&system);
    pages = VirtualAlloc(NULL, system.dwPageSize * 2, MEM_RESERVE | MEM_COMMIT,
        PAGE_READWRITE);
    CHECK(pages != NULL);
    if (!pages) return;
    if (!VirtualProtect(pages + system.dwPageSize, system.dwPageSize,
            PAGE_NOACCESS, &old_protection)) {
        CHECK(FALSE);
        VirtualFree(pages, 0, MEM_RELEASE);
        return;
    }
    guarded_title = (LARGE_STRING *)(pages + system.dwPageSize - sizeof(title));
    *guarded_title = title;
    __try {
        wow_native_text_capture(&converted, guarded_title);
        CHECK(converted.length == title.Length && converted.buffer_upper == 0);
        CHECK(converted.buffer == (ULONG)(ULONG_PTR)title.Buffer);
        CHECK(converted.maximum_length_and_ansi ==
            (title.MaximumLength | 0x80000000u));
        window = wow_dialog_native_create_window(ansi_creator ? WS_EX_ANSICREATOR : 0,
            atom, guarded_title, WS_OVERLAPPED, 10, 10, 120, 80, NULL, NULL, module,
            &parameter, 0x030a);
        CHECK(!memcmp(guarded_title, &title, sizeof(title)));
    } __finally {
        error = GetLastError();
        CHECK(VirtualFree(pages, 0, MEM_RELEASE));
        SetLastError(error);
    }
    CHECK(window != NULL);
    if (!window) return;
    CHECK(window == seen_window && nc_creates == 1 && creates == 1);
    CHECK(!IsWindowVisible(window));
    CHECK(GetWindowTextW(window, observed, ARRAYSIZE(observed)) == 2);
    CHECK(observed[0] == L'A' && observed[1] == L'B' && observed[2] == 0);
    CHECK((GetWindowLongW(window, GWL_EXSTYLE) & WS_EX_ANSICREATOR) == 0);
    CHECK(SendMessageW(window, WM_NOTIFYFORMAT, 0, NF_QUERY) ==
        (ansi_creator ? NFR_ANSI : NFR_UNICODE));
    /* Worker-owned thread/hidden window only. The original queue reset
     * clears both identities without the notifications of public setters. */
    SetActiveWindow(window);
    SetFocus(window);
    CHECK(GetActiveWindow() == window && GetFocus() == window);
    focus_notifications = 0;
    CHECK(wow_dialog_native_zap_active_and_focus());
    CHECK(GetActiveWindow() == NULL && GetFocus() == NULL);
    CHECK(focus_notifications == 0);
    CHECK(wow_dialog_native_zap_active_and_focus());
    CHECK(GetActiveWindow() == NULL && GetFocus() == NULL);
    CHECK(focus_notifications == 0);
    CHECK(DestroyWindow(window));
    CHECK(destroys == 1 && !IsWindow(window));
}

static void check_edit_context(void)
{
    wow_edit_context context = {0};
    wow_edit_context *outer = wow_edit_current;
    TEXTMETRICW metrics = {0};
    UINT lines = 0;
    HDC dc;
    HGDIOBJ font;
    int height = 0;

    {
        wow_edit_context button = {0}, full = {0};
        unsigned sample, mode, n;
        LARGE_INTEGER frequency, start, end;
        CHECK(!wow_control_capture_drawing_context(NULL) && GetLastError() == ERROR_INVALID_PARAMETER);
        CHECK(wow_edit_capture_context(&full));
        SetLastError(0x7319);
        CHECK(wow_control_capture_drawing_context(&button));
        CHECK(GetLastError() == 0x7319 && wow_edit_current == outer);
        CHECK(button.BitCount == full.BitCount &&
            !memcmp(&button.screen_rect, &full.screen_rect, sizeof(RECT)) &&
            !memcmp(&button.tmSysFont, &full.tmSysFont, sizeof(TEXTMETRICW)) &&
            button.cxSysFontChar == full.cxSysFontChar && button.cySysFontChar == full.cySysFontChar);
        CHECK(!button.dtCaretBlink && !button.dtLBSearch && !button.PUSIFlags &&
            !button.ucWheelScrollLines && !button.wMaxLeftOverlapChars && !button.wMaxRightOverlapChars);
        if (GetEnvironmentVariableW(L"WOW_CAPTURE_BENCH", NULL, 0)) {
            QueryPerformanceFrequency(&frequency);
            for (sample = 0; sample < 9; ++sample) for (mode = 0; mode < 2; ++mode) {
                QueryPerformanceCounter(&start);
                for (n = 0; n < 1000; ++n)
                    CHECK(mode ? wow_control_capture_drawing_context(&button) : wow_edit_capture_context(&full));
                GdiFlush(); QueryPerformanceCounter(&end);
                fprintf(stderr, "capture mode=%u sample=%u calls=1000 us=%.3f\n", mode, sample,
                    (double)(end.QuadPart-start.QuadPart)*1e6/frequency.QuadPart);
            }
        }
    }
    CHECK(!wow_edit_capture_context(NULL) && GetLastError() == ERROR_INVALID_PARAMETER);
    SetLastError(0x7319);
    CHECK(wow_edit_capture_context(&context));
    CHECK(GetLastError() == 0x7319 && wow_edit_current == outer);
    CHECK(context.dtLBSearch == GetDoubleClickTime() * 4);
    CHECK(context.dtScroll == context.dtLBSearch / 5);
    CHECK(context.dtCaretBlink == GetCaretBlinkTime());
    CHECK(SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &lines, 0) &&
        context.ucWheelScrollLines == lines);
    dc = CreateICW(L"DISPLAY", NULL, NULL, NULL);
    CHECK(dc != NULL);
    if (dc) {
        CHECK(!context.screen_rect.left && !context.screen_rect.top &&
            context.screen_rect.right == GetDeviceCaps(dc, DESKTOPHORZRES) &&
            context.screen_rect.bottom == GetDeviceCaps(dc, DESKTOPVERTRES));
        CHECK(context.screen.BitCount == (UINT)GetDeviceCaps(dc, PLANES) *
            (UINT)GetDeviceCaps(dc, BITSPIXEL));
        CHECK(DeleteDC(dc));
    }
    dc = CreateCompatibleDC(NULL);
    CHECK(dc != NULL);
    if (!dc) return;
    font = SelectObject(dc, GetStockObject(SYSTEM_FONT));
    CHECK(font && font != HGDI_ERROR);
    if (font && font != HGDI_ERROR) {
        int width = wow_edit_native_GdiGetCharDimensions(dc, &metrics, &height);
        CHECK(width > 0 && context.cxSysFontChar == width &&
            context.cySysFontChar == height &&
            !memcmp(&context.tmSysFont, &metrics, sizeof(metrics)));
        SelectObject(dc, font);
    }
    CHECK(DeleteDC(dc));
}

int __cdecl wow_dialog_native_creation_fixture(void)
{
    HINSTANCE module = GetModuleHandleW(NULL);
    WNDCLASSEXW registration = {sizeof(registration)};
    ATOM atom;
    registration.lpfnWndProc = window_proc;
    registration.hInstance = module;
    registration.lpszClassName = class_name;
    if (!wow_dialog_native_ready(WOW_DIALOG_CREATE_WINDOW)) {
        fprintf(stderr, "native_dialog_dependency_unavailable=%lu\n", GetLastError());
        return 2;
    }
    atom = RegisterClassExW(&registration);
    if (!atom) {
        fprintf(stderr, "native_dialog_registration_failed=%lu\n", GetLastError());
        return 3;
    }
    run_creation(atom, module, FALSE);
    run_creation(atom, module, TRUE);
    check_edit_context();
    if (GetEnvironmentVariableW(L"WOW_DIALOG_CAPTURE_BENCH", NULL, 0)) {
        unsigned mode, sample, n;
        LARGE_INTEGER frequency, start, end;
        wow_user_runtime runtime = WOW_USER_RUNTIME_INITIALIZER;
        wow_user_runtime_thread binding = {0};
        wow_user_task_lifecycle lifecycle = {0};
        wow_task_order_thread thread = {0};
        /* Capture-only benchmark: controlled valid task/class-table inputs;
         * all preference, display and font work uses the real providers. */
        runtime.lifecycle = &lifecycle;
        lifecycle.initialized = TRUE;
        thread.ppi = &lifecycle.process;
        CHECK(wow_user_runtime_bind(&binding, &runtime, &thread, NULL));
        if (!binding.runtime) return 1;
        QueryPerformanceFrequency(&frequency);
        for (mode=0; mode<2; ++mode) for (sample=0; sample<9; ++sample) {
            QueryPerformanceCounter(&start);
            for (n=0; n<1000; ++n) {
                wow_dialog_context context = {0};
                CHECK(wow_dialog_capture_context(&context, mode));
                wow_dialog_release_context(&context);
            }
            GdiFlush(); QueryPerformanceCounter(&end);
            fprintf(stderr,"dialog_capture font=%u sample=%u calls=1000 us=%.3f\n",
                mode,sample,(double)(end.QuadPart-start.QuadPart)*1e6/frequency.QuadPart);
        }
        CHECK(wow_user_runtime_unbind(&binding));
    }


    SetLastError(0);
    CHECK(wow_dialog_native_create_window(0, 0, NULL, 0, 0, 0, 0, 0,
        NULL, NULL, module, NULL, 0x030a) == NULL);
    CHECK(GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK(UnregisterClassW((LPCWSTR)(ULONG_PTR)atom, module));
    fprintf(stderr, "native_dialog_creation_failures=%u\n", failures);
    return failures != 0;
}
