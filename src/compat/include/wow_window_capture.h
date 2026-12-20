#ifndef COMPAT_WOW_WINDOW_CAPTURE_H
#define COMPAT_WOW_WINDOW_CAPTURE_H

#include <windows.h>

/* Native SDK message operands only; original WOW retains all conversion.
 * Caller supplies four slots. No window queries or guest allocation occur. */
ULONG WINAPI wow_user_message_window_roots(UINT, WPARAM, LPARAM, HWND [4]);
ULONG WINAPI wow_user_queue_window_roots(const MSG *, HWND [4]);
ULONG WINAPI wow_user_message_return_roots(UINT, WPARAM, LPARAM, LRESULT, HWND [4]);

#endif
