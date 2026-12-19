#include "edit-drawing/precomp.h"
#include <stdio.h>
#include <string.h>

/* DrawFrame uses a capture boundary. DrawPushButton uses a real DC.
 * Original draw.c uses /Gz, as does the original EDIT provider. */
HBRUSH ahbrSystem[COLOR_MAX], ghbrGray;
int drawing_fixture_CXBORDER = 2, drawing_fixture_CYBORDER = 3;
static POLYPATBLT captured[4];
static DWORD operation;
static unsigned calls, failures;
static HDC expected_dc = (HDC)(ULONG_PTR)7;
#define CHECK(x) do { if (!(x)) { ++failures; printf("FAIL line %d\n", __LINE__); } } while (0)

BOOL WINAPI drawing_fixture_poly(HDC dc, DWORD rop, PPOLYPATBLT data,
    DWORD count, DWORD mode)
{
    CHECK(dc == expected_dc && count == 4 && mode == PPB_BRUSH);
    if (count == 4) CopyMemory(captured, data, sizeof(captured));
    operation = rop; ++calls;
    return FALSE; /* DrawFrame reports success even when the blit fails. */
}

static void rectangle(unsigned index, int x, int y, int cx, int cy, HBRUSH brush)
{
    CHECK(captured[index].x == x && captured[index].y == y);
    CHECK(captured[index].cx == cx && captured[index].cy == cy);
    CHECK(captured[index].BrClr.hbr == brush);
}

struct drawing_display drawing_display = {32};
COLORREF drawing_colors[COLOR_MAX];

/* Exercise the original state selection with USER32 leaves on a real DIB.
 * The expected border uses the native flags for each case. The expected
 * interior uses a selected brush and PATCOPY independently of FillRect. */
static void push_button_contract(void)
{
    static const struct {
        UINT state, flags, depth, edge, style;
        COLORREF highlight;
        int fill;
    } cases[] = {
        {0, BF_SOFT, 32, EDGE_RAISED, BF_SOFT, 0, COLOR_3DFACE},
        {DFCS_PUSHED, BF_FLAT, 32, EDGE_SUNKEN, BF_FLAT, 0, COLOR_3DFACE},
        {DFCS_INACTIVE, BF_ADJUST, 32, EDGE_RAISED, 0, 0, COLOR_3DFACE},
        {DFCS_CHECKED, BF_ADJUST, 32, EDGE_SUNKEN, 0, 0, COLOR_3DHILIGHT},
        {DFCS_CHECKED, BF_SOFT, 32, EDGE_SUNKEN, BF_SOFT, RGB(255,255,255), -1},
        {DFCS_CHECKED, 0, 4, EDGE_SUNKEN, 0, RGB(11,22,33), -1},
        {DFCS_CHECKED | DFCS_PUSHED, BF_MONO | BF_FLAT | BF_ADJUST,
            1, EDGE_SUNKEN, BF_MONO | BF_FLAT, RGB(23,45,67), -1}
    };
    enum { width = 64, height = 40 };
    DWORD expected[width * height], *bits = NULL;
    BITMAPINFO info = {0};
    HDC dc;
    HBITMAP bitmap, old;
    HBRUSH previous;
    RECT input = {2, 2, 54, 34}, inner, actual;
    POINT origin;
    unsigned i;
    DWORD objects;

    if (!wow_edit_drawing_ready()) { CHECK(FALSE); return; }
    ghbrGray = wow_edit_gray_brush;
    ahbrSystem[COLOR_3DFACE] = wow_edit_system_brushes[COLOR_3DFACE];
    ahbrSystem[COLOR_3DHILIGHT] = wow_edit_system_brushes[COLOR_3DHILIGHT];
    drawing_colors[COLOR_3DFACE] = RGB(91,102,113);
    objects = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    dc = CreateCompatibleDC(NULL);
    CHECK(dc != NULL);
    if (!dc) return;
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
    CHECK(bitmap != NULL);
    if (!bitmap) { DeleteDC(dc); return; }
    old = SelectObject(dc, bitmap);
    CHECK(old != NULL);
    CHECK(SetViewportOrgEx(dc, 3, 1, NULL));
    CHECK(SetBrushOrgEx(dc, 1, 2, NULL));
    CHECK(IntersectClipRect(dc, 4, 0, 60, 37) != ERROR);
    SetRect(&actual, 4, 0, 60, 37);
    CHECK(GetClipBox(dc, &inner) == SIMPLEREGION && EqualRect(&inner, &actual));
    for (i = 0; i < ARRAYSIZE(cases); ++i) {
        int fill = cases[i].fill;
        drawing_display.BitCount = cases[i].depth;
        drawing_colors[COLOR_3DHILIGHT] = cases[i].highlight;
        inner = actual = input;
        CHECK(GdiFlush());
        ZeroMemory(bits, sizeof(expected));
        CHECK(DrawEdge(dc, &inner, cases[i].edge, BF_ADJUST | BF_RECT | cases[i].style));
        CHECK(inner.left > input.left && inner.top > input.top && !IsRectEmpty(&inner));
        SetBkColor(dc, cases[i].highlight);
        SetTextColor(dc, drawing_colors[COLOR_3DFACE]);
        previous = SelectObject(dc, fill < 0 ? ghbrGray : ahbrSystem[fill]);
        CHECK(previous != NULL);
        CHECK(PatBlt(dc, inner.left, inner.top, inner.right - inner.left,
            inner.bottom - inner.top, PATCOPY));
        CHECK(SelectObject(dc, previous) != NULL);
        CHECK(GdiFlush());
        CopyMemory(expected, bits, sizeof(expected));
        ZeroMemory(bits, sizeof(expected));
        SetBkColor(dc, 0x1234);
        SetTextColor(dc, 0x5678);
        DrawPushButton(dc, &actual, cases[i].state, cases[i].flags);
        CHECK(GdiFlush());
        CHECK(!memcmp(bits, expected, sizeof(expected)));
        CHECK(EqualRect(&actual, (cases[i].flags & BF_ADJUST) ? &inner : &input));
        CHECK(GetBkColor(dc) == 0x1234 && GetTextColor(dc) == 0x5678);
        CHECK(GetCurrentObject(dc, OBJ_BRUSH) == previous);
        CHECK(GetBrushOrgEx(dc, &origin) && origin.x == 1 && origin.y == 2);
    }
    SetRect(&actual, 8, 8, 9, 9);
    inner = actual;
    DrawEdge(dc, &inner, EDGE_RAISED, BF_RECT | BF_ADJUST);
    DrawPushButton(dc, &actual, 0, BF_ADJUST);
    CHECK(EqualRect(&actual, &inner));
    CHECK(SelectClipRgn(dc, NULL) == SIMPLEREGION);
    CHECK(SetMapMode(dc, MM_ANISOTROPIC));
    CHECK(SetWindowExtEx(dc, 1, 1, NULL));
    CHECK(SetViewportExtEx(dc, -1, 1, NULL));
    CHECK(SetViewportOrgEx(dc, width, 0, NULL));
    CHECK(FillRect(dc, &input, (HBRUSH)(ULONG_PTR)(COLOR_WINDOW + 1)));
    CHECK(GetPixel(dc, 20, 10) == GetSysColor(COLOR_WINDOW));
    CHECK(InvertRect(dc, &input));
    CHECK(GetPixel(dc, 20, 10) == (GetSysColor(COLOR_WINDOW) ^ 0xffffff));
    CHECK(InvertRect(dc, &input));
    CHECK(GetPixel(dc, 20, 10) == GetSysColor(COLOR_WINDOW));
    CHECK(SelectObject(dc, old) == bitmap);
    CHECK(DeleteObject(bitmap));
    CHECK(DeleteDC(dc));
    CHECK(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == objects);
}
int __cdecl main(void)
{
    RECT input = {10, 20, 110, 90}, output = {0};
    HBRUSH frame = (HBRUSH)(ULONG_PTR)9;
    ahbrSystem[COLOR_WINDOWFRAME] = frame;
    ghbrGray = (HBRUSH)(ULONG_PTR)0x111;
    CHECK(CopyInflateRect(&output, &input, 2, 3));
    CHECK(output.left == 8 && output.top == 17 && output.right == 112 && output.bottom == 93);
    CHECK(CopyInflateRect(&output, &output, -2, -3));
    CHECK(EqualRect(&output, &input));
    CHECK(DrawFrame((HDC)(ULONG_PTR)7, &input, 2, DF_WINDOWFRAME));
    CHECK(calls == 1 && operation == PATCOPY);
    rectangle(0, 10, 20, 4, 64, frame);
    rectangle(1, 14, 20, 96, 6, frame);
    rectangle(2, 10, 84, 96, 6, frame);
    rectangle(3, 106, 26, 4, 64, frame);
    CHECK(DrawFrame((HDC)(ULONG_PTR)7, &input, 1, DF_GRAY | DF_PATINVERT));
    CHECK(calls == 2 && operation == PATINVERT);
    rectangle(0, 10, 20, 2, 67, ghbrGray);
    rectangle(1, 12, 20, 98, 3, ghbrGray);
    rectangle(2, 10, 87, 98, 3, ghbrGray);
    rectangle(3, 108, 23, 2, 67, ghbrGray);
    CHECK(EqualRect(&input, &output));
    CHECK(COLOR_MAX == COLOR_MENUBAR + 1);
    ahbrSystem[COLOR_MENUBAR] = (HBRUSH)(ULONG_PTR)31;
    CHECK(DrawFrame(expected_dc, &input, 1, COLOR_MENUBAR << 3));
    CHECK(calls == 3 && operation == PATCOPY);
    rectangle(0, 10, 20, 2, 67, ahbrSystem[COLOR_MENUBAR]);
    CHECK((DF_GRAY >> 3) == COLOR_MAX);
    push_button_contract();
    printf("original_edit_drawing_failures=%u\n", failures);
    return failures != 0;
}
