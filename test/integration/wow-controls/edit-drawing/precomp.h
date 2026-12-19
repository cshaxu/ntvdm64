#ifndef WOW_EDIT_DRAWING_FIXTURE_PRECOMP_H
#define WOW_EDIT_DRAWING_FIXTURE_PRECOMP_H
#include <windows.h>
#include "non-mvdm/windows/core/w32inc/w32gdip.h"
#include "wow_user_client_view_layout.h"

#include "wow_control_brushes.h"
extern HBRUSH ahbrSystem[COLOR_MAX], ghbrGray;
extern int drawing_fixture_CXBORDER, drawing_fixture_CYBORDER;
BOOL WINAPI drawing_fixture_poly(HDC, DWORD, PPOLYPATBLT, DWORD, DWORD);
#define UserPolyPatBlt drawing_fixture_poly
BOOL WINAPI DrawFrame(HDC, PRECT, int, int);
BOOL APIENTRY CopyInflateRect(LPRECT, CONST RECT *, int, int);
extern struct drawing_display { UINT BitCount; } drawing_display;
extern COLORREF drawing_colors[COLOR_MAX];
#define gpsi (&drawing_display)
#define SYSHBR(index) ahbrSystem[COLOR_##index]
#define UserSetBkColor SetBkColor
#define UserSetTextColor SetTextColor
VOID WINAPI DrawPushButton(HDC, LPRECT, UINT, UINT);
#undef SYSMETRTL
#define SYSMETRTL(index) drawing_fixture_##index
#undef SYSRGBRTL
#define SYSRGBRTL(index) drawing_colors[COLOR_##index]
#undef SYSHBRUSH
#define SYSHBRUSH(index) ahbrSystem[index]
#define UserAssert(condition) ((void)0)
#endif
