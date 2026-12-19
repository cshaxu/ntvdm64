#include "wow_user_client_view_layout.h"
#include "non-mvdm/windows/core/w32inc/w32gdip.h"
#include "wow_edit_entry_bindings.h"
#include "wow_edit_native_bindings.h"
#include <stdio.h>

__declspec(thread) wow_edit_context *wow_edit_current;
/* Explicit fixture task input; the product obtains this from its bound task. */
#include "wow_task_init_bindings.h"
const wow_task_client_info *WINAPI wow_edit_client_info(void)
{
    static const wow_task_client_info info = { WOW_TASK_TIF_16BIT, 0x030a, 0, 0 };
    return &info;
}
DWORD WINAPI wow_edit_native_GdiGetCodePage(HDC dc)
{
    typedef DWORD (WINAPI *provider)(HDC);
    provider call = (provider)GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "GdiGetCodePage");
    return call ? call(dc) : 0;
}
BOOL WINAPI wow_edit_native_GdiValidateHandle(HANDLE object)
{
    typedef BOOL (WINAPI *provider)(HANDLE);
    provider call = (provider)GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "GdiValidateHandle");
    return call ? call(object) : FALSE;
}
DWORD WINAPI wow_edit_native_SetLayoutWidth(HDC dc, LONG width, DWORD layout)
{
    typedef DWORD (WINAPI *layout_fn)(HDC, LONG, DWORD);
    layout_fn call = (layout_fn)GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "SetLayoutWidth");
    return call ? call(dc, width, layout) : GDI_ERROR;
}
static unsigned failures;
#define CHECK(x) do { if (!(x)) { ++failures; printf("FAIL line=%d\n", __LINE__); } } while (0)

/* Compare the WOW ANSI entry with the native Unicode layout. */
#pragma comment(linker, "/alternatename:_original_draw_text@24=_DrawTextExA@24")
int WINAPI original_draw_text(HDC, LPSTR, int, LPRECT, UINT, LPDRAWTEXTPARAMS);
int WINAPI wow_edit_native_GdiGetCharDimensions(HDC dc, TEXTMETRICW *metrics, LPINT height)
{
    typedef int (WINAPI *dimensions_proc)(HDC, TEXTMETRICW *, LPINT);
    dimensions_proc function = (dimensions_proc)GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "GdiGetCharDimensions");
    CHECK(function != NULL);
    return function ? function(dc, metrics, height) : 0;
}
static void check_tab_text(HDC dc, wow_edit_context *context)
{
    char ansi[] = "a\tb";
    SIZE last = {0};
    const WCHAR text[] = L"a\tb";
    INT tabs[] = {32, 80}, height;
    RECT local = {0,0,80,40}, system = local;
    DWORD extent;
    context->cxSysFontChar = wow_edit_native_GdiGetCharDimensions(dc, &context->tmSysFont, &height);
    context->cySysFontChar = height;
    CHECK(GetTextExtentPoint32W(dc, L"b", 1, &last));
    extent = MAKELONG(32 + last.cx, last.cy);
    CHECK(GetTabbedTextExtentW(dc, text, 3, 2, tabs) == extent);
    CHECK((DWORD)TabbedTextOutW(dc, 0, 0, text, 3, 2, tabs, 0) == extent);
    /* USER32 accepts an empty run and preserves its measured line height. */
    CHECK(GetTabbedTextExtentW(dc, text, 0, 0, NULL) == MAKELONG(0, height));
    CHECK(GetTabbedTextExtentW(dc, text, -1, 2, tabs) == extent);
    CHECK(GetTabbedTextExtentA(dc, "a\tb", -1, 2, tabs) == extent);
    CHECK(GetTabbedTextExtentA(dc, "a\tb", 3, 2, tabs) == extent);
    CHECK(original_draw_text(dc, ansi, -2, &local, DT_CALCRECT, NULL) == 0);
    CHECK(original_draw_text(dc, ansi, 3, &local, DT_CALCRECT | DT_EXPANDTABS, NULL) ==
          DrawTextW(dc, text, 3, &system, DT_CALCRECT | DT_EXPANDTABS));
    CHECK(EqualRect(&local, &system));
    local = system = (RECT){0,0,80,40};
    CHECK(original_draw_text(dc, ansi, 3, &local, DT_CALCRECT | DT_INTERNAL, NULL) == height);
    context->tmSysFont.tmCharSet ^= 0xff;
    CHECK(original_draw_text(dc, ansi, 3, &system, DT_CALCRECT | DT_INTERNAL, NULL) == height);
    context->tmSysFont.tmCharSet ^= 0xff;
    CHECK(EqualRect(&local, &system));
}
static unsigned callbacks;
static BOOL CALLBACK paint(HDC dc, LPARAM data, WPARAM parameter, int width, int height)
{
    ++callbacks;
    CHECK(parameter == 0 && width == 7 && height == 3);
    if (data)
        CHECK(DrawStateW(dc, NULL, paint, 0, 0, 0, 0, width, height, DST_COMPLEX));
    return PatBlt(dc, 0, 0, width, height, BLACKNESS);
}
int __cdecl main(int argc, char **argv)
{
    wow_edit_context context = {0};
    HDC screen = GetDC(NULL), dc = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, 80, 40);
    HGDIOBJ previous = SelectObject(dc, bitmap);
    CHECK(screen && dc && bitmap && previous && previous != HGDI_ERROR);
    ReleaseDC(NULL, screen);
    context.screen.BitCount = 32;
    wow_edit_current = &context;
    check_tab_text(dc, &context);
    for (int i = 0; i < 4; ++i) {
        POINT origin = {0};
        CHECK(SetViewportOrgEx(dc, 3, 4, NULL));
        CHECK(PatBlt(dc, 0, 0, 40, 20, WHITENESS));
        callbacks = 0;
        CHECK(DrawStateW(dc, GetStockObject(BLACK_BRUSH), paint, 1, 0, 11, 12, 7, 3,
            DST_COMPLEX | ((i & 1) ? DSS_UNION : 0) | ((i & 2) ? DSS_RIGHT : 0)));
        CHECK(callbacks == 2);
        CHECK(GetViewportOrgEx(dc, &origin) && origin.x == 3 && origin.y == 4);
        int black = 0;
        for (int y = 12; y < 15; ++y)
            for (int x = 11; x < 18; ++x)
                if (GetPixel(dc, x, y) == 0) ++black;
        CHECK((i & 1) ? black > 0 && black < 21 : black == 21);
    }
    CHECK(SelectObject(dc, previous) == bitmap);
    CHECK(DeleteObject(bitmap));
    CHECK(DeleteDC(dc));
    printf("native_draw_state_failures=%u\n", failures);
    return failures != 0;
}
