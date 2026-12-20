#ifndef WOW_EDIT_RECONCILE_H
#define WOW_EDIT_RECONCILE_H
#include <windows.h>

/* Import an in-place Win16 buffer edit. The caller owns a stable NUL-terminated
 * copy (bytes excludes NUL) and scopes synthetic notifications and callbacks. */
BOOL WINAPI wow_edit_reconcile(HWND window, WNDPROC native_a, LPCSTR guest,
                                UINT bytes, BOOL multiline);
#endif
