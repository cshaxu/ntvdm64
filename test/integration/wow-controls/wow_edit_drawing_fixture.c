#include "edit-drawing/precomp.h"
#include <stdio.h>
#include <string.h>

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
    printf("original_edit_drawing_failures=%u\n", failures);
    return failures != 0;
}
