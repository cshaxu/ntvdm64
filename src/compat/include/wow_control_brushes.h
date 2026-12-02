#ifndef WOW_CONTROL_BRUSHES_H
#define WOW_CONTROL_BRUSHES_H
#include <windows.h>
#include "wow_gdi_alias.h"

/* Share the selected XP USER range with pseudo-brush decoding. */
#define WOW_EDIT_COLOR_COUNT (WOW_GDI_SYSTEM_COLOR_END + 1)
extern HBRUSH wow_edit_system_brushes[WOW_EDIT_COLOR_COUNT];
extern HBRUSH wow_edit_gray_brush;
BOOL WINAPI wow_edit_drawing_ready(void);
#endif
