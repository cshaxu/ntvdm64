#ifndef WOW_EDIT_ENTRY_BINDINGS_H
#define WOW_EDIT_ENTRY_BINDINGS_H
#include <windows.h>
#include "wow_window_client_state_bindings.h"

struct wow_window_words_binding;
struct wow_native_edit **wow_edit_slot(struct wow_window_words_binding *);
BOOL wow_edit_notify(WPARAM, LPARAM);

/* Scoped entries for the native EDIT class. Native HWND
 * registration, class selection and terminal ownership remain with their
 * existing bindings. These entries do not allocate another window registry. */
LRESULT CALLBACK wow_edit_window_procA(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK wow_edit_window_procW(HWND, UINT, WPARAM, LPARAM);
/* Original client control selection, shared by class binding, explicit
 * creation and task-exit patching. NULL means this group does not own it. */
WNDPROC WINAPI wow_control_client_procedure(WORD fnid, BOOL unicode);
/* Terminal owner calls while HWND identity is still enrolled. Establishes
 * the same task/borrow permission as normal EDIT entry, then invokes the
 * canonical EDIT/ComboBox/ListBox finalizer after application destruction
 * dispatch and before retirement, never the application subclass. */
BOOL WINAPI wow_control_finalize_bound(HWND);
#endif
