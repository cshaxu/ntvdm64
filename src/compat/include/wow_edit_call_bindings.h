#ifndef WOW_EDIT_CALL_BINDINGS_H
#define WOW_EDIT_CALL_BINDINGS_H
#include <windows.h>
#include "wow_control_fnid_provider.h"
/* ADAPTER-WOW-061: original EDIT caller shape; existing native boundary
 * handles CTLCOLOR reentry. HWND/HDC/HBRUSH are already native identities. */
BOOL WINAPI wow_edit_FillWindow(HWND, HWND, HDC, HBRUSH);
struct wow_task_client_info;
/* Borrowed from the currently bound WOW task, valid within its EDIT scope. */
const struct wow_task_client_info *WINAPI wow_edit_client_info(void);
/* Required original registration input. An unsupported internal FNID is a
 * binding invariant failure, never a zero size that bypasses validation. */
DWORD WINAPI wow_edit_control_extent(WORD);
#if defined(WOW_ORIGINAL_EDIT_CLIENT)
#include "wow_user_client_view_layout.h"
#endif
#ifdef WOW_ORIGINAL_EDIT_CLIENT
#include "wow_edit_entry_bindings.h"
#include "wow_native_controls.h"
#include "wow_edit_state_bindings.h"
#include "wow_user_private_access.h"
#include "wow_default_message_bindings.h"
#include "wow_dialog_state_bindings.h"
#include "wow_edit_menu_bindings.h"
#include "wow_window_client_state_bindings.h"
#include "wow_window_creation_binding.h"
#define CBFNID wow_edit_control_extent
#define GetClientInfo() wow_edit_client_info()
#define FillWindow wow_edit_FillWindow
/* Shared original control/dialog resource operations retain the existing
 * native-call execution/return owner; do not bypass it with SDK aliases. */
#define NtUserEnableWindow wow_native_EnableWindow
#define NtUserSetWindowPos wow_native_SetWindowPos
#define NtUserSetActiveWindow wow_native_SetActiveWindow
#undef NtUserSetForegroundWindow
#define NtUserSetForegroundWindow wow_native_SetForegroundWindow
#undef NtUserSetWindowContextHelpId
#define NtUserSetWindowContextHelpId wow_native_SetWindowContextHelpId
#undef NtUserSetCursorPos
#define NtUserSetCursorPos wow_native_SetCursorPos
#undef NtUserShowCursor
#define NtUserShowCursor wow_native_ShowCursor
#define NtUserShowWindow wow_native_ShowWindow
/* Original public winuser.h's Win1.x spelling is SW_SHOWNORMAL (both 1),
 * not a private dialog-show operation. Some SDK profiles omit the alias. */
#ifndef SHOW_OPENWINDOW
#define SHOW_OPENWINDOW SW_SHOWNORMAL
#endif
C_ASSERT(SHOW_OPENWINDOW == SW_SHOWNORMAL);
#define NtUserWaitMessage wow_user_wait_message
/* Bind the original symbolic operation, never its NT4 dispatch number. */
#define NtUserCallHwndLock(window, service) service(window)
#define NtUserCallHwnd(window, service) service(window)
#define NtUserCallNoParam(service) service()
#define NtUserSetCursor wow_native_SetCursor
#define NtUserGetDC GetDC
#define NtUserMessageBeep MessageBeep
#define NtUserSetWindowFNID wow_control_set_fnid
#define NtUserSetWindowLong wow_window_client_set_window_long
#define NtUserDestroyWindow wow_native_DestroyWindow
#endif
#endif
