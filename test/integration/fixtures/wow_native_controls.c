#include "compat/include/wow_native_controls.h"
#include "non-mvdm/windows/core/w32inc/w32gdip.h"
#include <stdio.h>
#include <imm.h>

static unsigned failures;
#define CHECK(c) do { if (!(c)) { ++failures; printf("FAIL line=%d error=%lu\n", __LINE__, GetLastError()); } } while (0)

/* Check the enumerator without changing the desktop's input method. */
static DWORD conversion, written, writes;
static BOOL readable;
static BOOL WINAPI read_mode(HIMC context, DWORD *mode, DWORD *sentence)
{
    if (!readable) return FALSE;
    *mode = conversion;
    *sentence = 1234;
    return TRUE;
}
static BOOL WINAPI write_mode(HIMC context, DWORD mode, DWORD sentence)
{
    CHECK(sentence == 1234);
    ++writes;
    written = mode;
    return FALSE;
}
#define ImmGetConversionStatus read_mode
#define ImmSetConversionStatus write_mode
#include "edit-ime.inc"
#undef ImmGetConversionStatus
#undef ImmSetConversionStatus

static void check_soft_keyboard(void)
{
    IMCENUMPROC sync = SyncSoftKbdState;
    conversion = IME_CMODE_NATIVE;
    CHECK(sync(NULL, TRUE) && !writes);
    readable = TRUE;
    CHECK(sync(NULL, FALSE) && !writes);
    CHECK(sync(NULL, TRUE) && writes == 1 && written == (conversion | IME_CMODE_SOFTKBD));
    conversion = written;
    CHECK(sync(NULL, FALSE) && writes == 2 && written == IME_CMODE_NATIVE);
}

int wow_fill_window_fixture(void);

int main(void)
{
    typedef UINT (WINAPI *font_assoc_fn)(void);
    font_assoc_fn font_assoc = (font_assoc_fn)GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "QueryFontAssocStatus");
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bitmap = CreateBitmap(8, 8, 1, 1, NULL);
    HGDIOBJ previous;
    TEXTMETRICW metrics;
    CHWIDTHINFO widths;
    POLYPATBLT rectangle = {0};
    int height = 0, width;
    HWND window;
    WCHAR result[32];
    const WCHAR title[] = L"native controls";
    wow_native_text_descriptor text = {sizeof(title) - sizeof(WCHAR),
        sizeof(title), (ULONG)(ULONG_PTR)title, 0};
    check_soft_keyboard();
    CHECK(dc != NULL && bitmap != NULL);
    SetLastError(0x1234);
    CHECK(wow_control_native_ready(WOW_CONTROL_CHAR_DIMENSIONS) && GetLastError() == 0x1234);
    CHECK(wow_control_native_ready(WOW_CONTROL_CHAR_DIMENSIONS) && GetLastError() == 0x1234);
    CHECK(font_assoc != NULL);
    if (font_assoc) CHECK(wow_edit_native_QueryFontAssocStatus() == font_assoc());
    if (dc && bitmap) {
        previous = SelectObject(dc, bitmap);
        width = wow_edit_native_GdiGetCharDimensions(dc, &metrics, &height);
        CHECK(width > 0 && height == metrics.tmHeight);
        CHECK(wow_edit_native_GdiGetCharDimensions(dc, NULL, &height) == width);
        CHECK(wow_edit_native_GetCharWidthInfo(dc, &widths));
        ZeroMemory(result, sizeof(result));
        CHECK(wow_edit_native_GetTextFaceAliasW(dc, ARRAYSIZE(result), result) > 0);
        CHECK(result[0] != L'\0');
        rectangle.cx = rectangle.cy = 8;
        rectangle.BrClr.hbr = GetStockObject(WHITE_BRUSH);
        CHECK(wow_edit_native_PolyPatBlt(dc, PATCOPY, &rectangle, 1, PPB_BRUSH));
        CHECK(GetPixel(dc, 0, 0) == RGB(255,255,255));
        SelectObject(dc, previous);
    }
    if (bitmap) DeleteObject(bitmap);
    if (dc) DeleteDC(dc);
    window = CreateWindowExW(0, L"STATIC", L"before", WS_POPUP,
        0, 0, 8, 8, NULL, NULL, GetModuleHandleW(NULL), NULL);
    CHECK(window != NULL);
    if (window) {
        HWND previous_capture = GetCapture();
        HCURSOR previous_cursor = GetCursor();
        HCURSOR arrow = LoadCursorW(NULL, IDC_ARROW);
        SetCapture(window);
        SetCursor(arrow);
        CHECK(GetCapture() == window && GetCursor() == arrow);
        wow_edit_native_HideCursorNoCapture();
        CHECK(GetCapture() == window && GetCursor() == arrow);
        SetCursor(previous_cursor);
        if (previous_capture) SetCapture(previous_capture);
        else ReleaseCapture();
        CHECK(wow_native_set_window_text(window, &text));
        CHECK(GetWindowTextW(window, result, 32) == 15 && !lstrcmpW(result, title));
        CHECK(wow_native_set_window_text(window, NULL));
        CHECK(GetWindowTextLengthW(window) == 0);
        CHECK(DestroyWindow(window));
    }
    CHECK(wow_fill_window_fixture() == 0);
    printf("native-controls failures=%u\n", failures);
    return failures ? 1 : 0;
}
