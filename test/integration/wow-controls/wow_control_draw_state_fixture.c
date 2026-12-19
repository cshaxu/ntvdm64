#include <windows.h>
#include <stdio.h>
static unsigned failures;
#define CHECK(x) do { if (!(x)) { ++failures; printf("FAIL line=%d\n", __LINE__); } } while (0)

static void check_tab_text(HDC dc)
{
    char ansi[] = "a\tb";
    SIZE last = {0};
    const WCHAR text[] = L"a\tb";
    INT tabs[] = {32, 80}, height;
    RECT local = {0,0,80,40}, system = local;
    DWORD extent;
    TEXTMETRICW tm;
    CHECK(GetTextMetricsW(dc, &tm));
    height = tm.tmHeight;
    CHECK(GetTextExtentPoint32W(dc, L"b", 1, &last));
    extent = MAKELONG(32 + last.cx, last.cy);
    CHECK(GetTabbedTextExtentW(dc, text, 3, 2, tabs) == extent);
    CHECK((DWORD)TabbedTextOutW(dc, 0, 0, text, 3, 2, tabs, 0) == extent);
    /* USER32 accepts an empty run and preserves its measured line height. */
    CHECK(GetTabbedTextExtentW(dc, text, 0, 0, NULL) == MAKELONG(0, height));
    CHECK(GetTabbedTextExtentW(dc, text, -1, 2, tabs) == extent);
    CHECK(GetTabbedTextExtentA(dc, "a\tb", -1, 2, tabs) == extent);
    CHECK(GetTabbedTextExtentA(dc, "a\tb", 3, 2, tabs) == extent);
    CHECK(DrawTextExA(dc, ansi, 3, &local, DT_CALCRECT | DT_EXPANDTABS, NULL) ==
          DrawTextW(dc, text, 3, &system, DT_CALCRECT | DT_EXPANDTABS));
    CHECK(EqualRect(&local, &system));
    local = system = (RECT){0,0,80,40};
    CHECK(DrawTextExA(dc, ansi, 3, &local, DT_CALCRECT | DT_INTERNAL, NULL) == height);
    CHECK(DrawTextExW(dc, (LPWSTR)text, 3, &system, DT_CALCRECT | DT_INTERNAL, NULL) == height);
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
    HDC screen = GetDC(NULL), dc = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, 80, 40);
    HGDIOBJ previous = SelectObject(dc, bitmap);
    CHECK(screen && dc && bitmap && previous && previous != HGDI_ERROR);
    ReleaseDC(NULL, screen);
    check_tab_text(dc);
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
