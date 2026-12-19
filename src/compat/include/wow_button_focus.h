#ifndef WOW_BUTTON_FOCUS_H
#define WOW_BUTTON_FOCUS_H
#include <windows.h>
/* USER32 supports the original Button state word at index zero. Read it
 * again after focus callbacks so that changed check and focus bits survive. */
static __inline void wow_button_focus_guard(HWND button, BOOL suppress)
{
    WORD state = GetWindowWord(button, 0);
    SetWindowWord(button, 0, (WORD)(suppress ? state | 0x80 : state & ~0x80));
}
#endif
