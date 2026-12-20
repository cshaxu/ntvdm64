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
#ifdef WOW_ORIGINAL_EDIT_CLIENT
#include "wow_user_client_view_layout.h"
#include "wow_window_client_state_bindings.h"
#define CBFNID wow_edit_control_extent
#define GetClientInfo() wow_edit_client_info()
#define NtUserGetDC GetDC
#define NtUserSetWindowLong wow_window_client_set_window_long
extern HANDLE hmodWOW32;
#define hmodUser ((HINSTANCE)hmodWOW32)
#endif
#endif
