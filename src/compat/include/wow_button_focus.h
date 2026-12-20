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

/* Native dialog translation brackets radio focus with BM_SETDONTCLICK.
 * Reproduce the XP Button bit even when a subclass swallowed the message. */
static __inline void wow_button_focus_message(const CWPRETSTRUCT *message)
{
    if (message->message == BM_SETDONTCLICK) {
        HWND button = message->hwnd;
        DWORD style = GetWindowLongW(button, GWL_STYLE) & BS_TYPEMASK;
        WCHAR name[16];
        if ((style == BS_RADIOBUTTON || style == BS_AUTORADIOBUTTON) &&
            GetClassNameW(button, name, ARRAYSIZE(name)) && !lstrcmpiW(name, L"Button"))
            wow_button_focus_guard(button, message->wParam != 0);
    }
}
#endif
