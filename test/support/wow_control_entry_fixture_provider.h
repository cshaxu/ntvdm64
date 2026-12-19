#ifndef WOW_CONTROL_ENTRY_FIXTURE_PROVIDER_H
#define WOW_CONTROL_ENTRY_FIXTURE_PROVIDER_H
#include "compat/include/wow_edit_entry_bindings.h"
#include <winternl.h>
#include "wow_user_client_view_layout.h"
/* Bind actual /Gz control bodies in /Gd fixtures, as product DLL attach does. */
LONG WINAPI fixture_EditWndProcA(HWND, UINT, WPARAM, LPARAM);
#pragma comment(linker, "/alternatename:_fixture_EditWndProcA@16=_EditWndProcA@16")
LONG WINAPI fixture_EditWndProcW(HWND, UINT, WPARAM, LPARAM);
#pragma comment(linker, "/alternatename:_fixture_EditWndProcW@16=_EditWndProcW@16")
BOOL WINAPI wow_original_finalize_control(HWND);
static const wow_control_entry_provider fixture_control_entry_provider = {
    fixture_EditWndProcA, fixture_EditWndProcW, FNID_BUTTON, FNID_EDIT, FNID_COMBOBOX,
    FNID_LISTBOX, FNID_COMBOLISTBOX,
    wow_original_finalize_control
};
#endif
