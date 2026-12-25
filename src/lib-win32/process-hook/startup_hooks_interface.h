#pragma once
#include <windows.h>
/* Startup-only transaction before application entry. Slots retain trampolines
 * for the process lifetime after commit. Abort only rolls back a transaction. */
DWORD lib_win32_process_hook_startup_begin(void);
DWORD lib_win32_process_hook_startup_attach(void *original_slot,void *replacement);
DWORD lib_win32_process_hook_startup_commit(void);
void lib_win32_process_hook_startup_abort(void);
