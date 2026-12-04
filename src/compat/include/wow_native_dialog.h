#ifndef COMPAT_WOW_NATIVE_DIALOG_H
#define COMPAT_WOW_NATIVE_DIALOG_H
#include "wow_native_controls.h"

/* Installed USER services. Callers own identity conversion and execution scopes. */
typedef enum wow_dialog_native_service {
    WOW_DIALOG_CREATE_WINDOW,
    WOW_DIALOG_ZAP_ACTIVE_FOCUS,
    WOW_DIALOG_SET_THREAD_STATE,
    WOW_DIALOG_SET_SYSTEM_MENU,
    WOW_DIALOG_QUERY_WINDOW,
    WOW_DIALOG_GET_THREAD_STATE
} wow_dialog_native_service;
/* Checks only the requested operation; unavailable services do not disable
 * unrelated dialog operations. Successful checks preserve LastError. */
BOOL WINAPI wow_dialog_native_ready(wow_dialog_native_service service);
BOOL WINAPI wow_dialog_current_foreground(void);
BOOL WINAPI wow_dialog_window_foreground(HWND);
POINT WINAPI wow_dialog_cursor_position(void);
BOOL WINAPI wow_dialog_native_zap_active_and_focus(void);
BOOL WINAPI wow_dialog_native_set_thread_state(DWORD, DWORD);
BOOL WINAPI wow_dialog_native_set_system_menu(HWND);
/* Caller supplies a resolved atom,
 * full native parent and counted native title. No identity or task lookup. */
HWND WINAPI wow_native_create_dialog_window(DWORD, ATOM,
    const wow_native_text_descriptor *, DWORD, int, int, int, int,
    HWND, HMENU, HANDLE, LPVOID, DWORD);
#endif
