#ifndef WOW_DRAW_TEXT_H
#define WOW_DRAW_TEXT_H
#include <windows.h>

/* WU32DrawTextEx consumes height and character count but keeps RECT local.
 * XP pre-4.0 clients still break a word when margins exhaust the line. */
static __inline int wow_draw_text(DWORD version, HDC dc, LPSTR text, int count,
    RECT *rect, UINT flags, DRAWTEXTPARAMS *params)
{
    if (count < -1) return 0;
    if (version < 0x0400 && (flags & DT_WORDBREAK)) {
        SIZE view, window;
        if (GetViewportExtEx(dc, &view) && GetWindowExtEx(dc, &window)) {
            int sign = (view.cx ^ window.cx) < 0 ? -1 : 1;
            int margins = params ? params->iLeftMargin + params->iRightMargin : 0;
            int width = (rect->right - rect->left) * sign - margins;
            if (!width && !(flags & DT_CALCRECT)) return 1;
            if (width <= 0) rect->right = rect->left + sign * (margins + 1);
        }
    }
    return DrawTextExA(dc, text, count, rect, flags, params);
}
#endif
