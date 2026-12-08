#include "../../adapter-mvdm-host-out/wow/edit-drawing/precomp.h"
#include <stdio.h>

/* Supplemental original geometry/dispatch witness, not raster/guest proof.
 * Original draw.c uses /Gz, as does the original EDIT provider. */
HBRUSH ahbrSystem[COLOR_MAX], ghbrGray;
int drawing_fixture_CXBORDER = 2, drawing_fixture_CYBORDER = 3;
static POLYPATBLT captured[4];
static DWORD operation;
static HBRUSH filled;
static unsigned calls, failures;
static HDC expected_dc = (HDC)(ULONG_PTR)7;
static BOOL poly_result;
#define CHECK(x) do { if (!(x)) { ++failures; printf("FAIL line %d\n", __LINE__); } } while (0)

BOOL WINAPI drawing_fixture_poly(HDC dc, DWORD rop, PPOLYPATBLT data,
    DWORD count, DWORD mode)
{
    CHECK(dc == expected_dc && (count == 4 || count == 1) && mode == PPB_BRUSH);
    if (count == 1) filled = data[0].BrClr.hbr;
    if (count == 4) CopyMemory(captured, data, sizeof(captured));
    operation = rop; ++calls;
    return poly_result; /* DrawFrame ignores it; XP ClientFrame returns it. */
}

static void rectangle(unsigned index, int x, int y, int cx, int cy, HBRUSH brush)
{
    CHECK(captured[index].x == x && captured[index].y == y);
    CHECK(captured[index].cx == cx && captured[index].cy == cy);
    CHECK(captured[index].BrClr.hbr == brush);
}

struct drawing_display drawing_display = {32};
COLORREF drawing_colors[COLOR_MAX];

static COLORREF background = 0x1234, foreground = 0x5678;
static unsigned color_changes;
COLORREF WINAPI drawing_back(HDC dc, COLORREF value)
{
    COLORREF old = background; (void)dc;
    background = value; ++color_changes; return old;
}
COLORREF WINAPI drawing_fore(HDC dc, COLORREF value)
{
    COLORREF old = foreground; (void)dc;
    foreground = value; ++color_changes; return old;
}
static void push_button_contract(void)
{
    RECT rect = {0, 0, 100, 40};
    ahbrSystem[COLOR_3DFACE] = (HBRUSH)(ULONG_PTR)0x120;
    ahbrSystem[COLOR_3DHILIGHT] = (HBRUSH)(ULONG_PTR)0x121;
    drawing_colors[COLOR_3DHILIGHT] = RGB(230,230,230);
    DrawPushButton(expected_dc, &rect, 0, BF_SOFT);
    CHECK(operation == PATCOPY);
    rectangle(0, 96, 3, 2, 34, ahbrSystem[COLOR_3DSHADOW]);
    CHECK(filled == ahbrSystem[COLOR_3DFACE] && rect.left == 0);
    DrawPushButton(expected_dc, &rect, DFCS_CHECKED, BF_ADJUST);
    CHECK(rect.left == 4 && rect.right == 96 && rect.top == 6 && rect.bottom == 34);
    CHECK(filled == ahbrSystem[COLOR_3DHILIGHT] && !color_changes);
    drawing_display.BitCount = 4;
    DrawPushButton(expected_dc, &rect, DFCS_CHECKED, 0);
    CHECK(filled == ghbrGray && color_changes == 4);
    CHECK(background == 0x1234 && foreground == 0x5678);
    drawing_display.BitCount = 32;
    drawing_colors[COLOR_3DHILIGHT] = RGB(255,255,255);
    DrawPushButton(expected_dc, &rect, DFCS_CHECKED, 0);
    CHECK(filled == ghbrGray && color_changes == 8);
    CHECK(background == 0x1234 && foreground == 0x5678);
    DrawPushButton(expected_dc, &rect, DFCS_PUSHED, 0);
    CHECK(filled == ahbrSystem[COLOR_3DFACE]);
}
static void recovered_rectangle_contract(void)
{
    RECT rect = {1, 2, 11, 22};
    HDC dc;
    HBITMAP bitmap, old;
    unsigned before = calls;
    ahbrSystem[COLOR_WINDOW] = (HBRUSH)(ULONG_PTR)0x140;
    poly_result = TRUE;
    CHECK(FillRect(expected_dc, &rect, (HBRUSH)(ULONG_PTR)(COLOR_WINDOW + 1)));
    CHECK(calls == before + 1 && filled == ahbrSystem[COLOR_WINDOW]);
    poly_result = FALSE;
    CHECK(!FillRect(expected_dc, &rect, (HBRUSH)(ULONG_PTR)0x150));
    CHECK(filled == (HBRUSH)(ULONG_PTR)0x150);
    dc = CreateCompatibleDC(NULL);
    bitmap = CreateBitmap(2, 2, 1, 1, NULL);
    CHECK(dc && bitmap);
    if (dc && bitmap) {
        old = (HBITMAP)SelectObject(dc, bitmap);
        SetRect(&rect, 0, 0, 2, 2);
        CHECK(PatBlt(dc, 0, 0, 2, 2, BLACKNESS));
        CHECK(InvertRect(dc, &rect));
        CHECK(GetPixel(dc, 0, 0) == RGB(255,255,255));
        CHECK(InvertRect(dc, &rect));
        CHECK(GetPixel(dc, 0, 0) == RGB(0,0,0));
        SelectObject(dc, old);
    }
    if (bitmap) DeleteObject(bitmap);
    if (dc) DeleteDC(dc);
}
static void mapping_sign_contract(void)
{
    HDC dc = CreateCompatibleDC(NULL);
    POINT sign = {0};
    CHECK(dc != NULL);
    if (!dc) return;
    CHECK(GetSignFromMappingMode(dc, &sign));
    CHECK(sign.x == 1 && sign.y == 1);
    CHECK(SetMapMode(dc, MM_ANISOTROPIC) != 0);
    CHECK(SetWindowExtEx(dc, 10, 10, NULL));
    CHECK(SetViewportExtEx(dc, -20, 30, NULL));
    CHECK(GetSignFromMappingMode(dc, &sign));
    CHECK(sign.x == -1 && sign.y == 1);
    CHECK(SetViewportExtEx(dc, 20, -30, NULL));
    CHECK(GetSignFromMappingMode(dc, &sign));
    CHECK(sign.x == 1 && sign.y == -1);
    CHECK(DeleteDC(dc));
    CHECK(!GetSignFromMappingMode(NULL, &sign));
}
static void client_frame_contract(void)
{
    HDC dc = CreateCompatibleDC(NULL);
    RECT rect = {10, 20, 110, 90};
    HBRUSH brush = (HBRUSH)(ULONG_PTR)11;
    unsigned before = calls;
    CHECK(dc != NULL);
    if (!dc) return;
    expected_dc = dc;
    poly_result = TRUE;
    CHECK(ClientFrame(dc, &rect, brush, PATCOPY, 2, 3));
    CHECK(calls == before + 1);
    rectangle(0, 10, 20, 100, 3, brush);
    rectangle(1, 10, 87, 100, 3, brush);
    rectangle(2, 10, 23, 2, 64, brush);
    rectangle(3, 108, 23, 2, 64, brush);
    poly_result = FALSE;
    CHECK(!ClientFrame(dc, &rect, brush, PATCOPY, 2, 3));
    CHECK(calls == before + 2);
    CHECK(!ClientFrame(NULL, &rect, brush, PATCOPY, 2, 3));
    CHECK(calls == before + 2);
    CHECK(DeleteDC(dc));
    expected_dc = (HDC)(ULONG_PTR)7;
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
    recovered_rectangle_contract();
    mapping_sign_contract();
    client_frame_contract();
    printf("original_edit_drawing_failures=%u\n", failures);
    return failures != 0;
}
