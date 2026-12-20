#ifndef WOW_DIALOG_PROCEDURE_BINDINGS_H
#define WOW_DIALOG_PROCEDURE_BINDINGS_H
#include "compat/include/wow_dialog_slots.h"
/* Task-exit target: entered through the existing native-call boundary. */
LRESULT CALLBACK wow_dialog_host_terminal_proc(HWND, UINT, WPARAM, LPARAM);
#endif
