#pragma once
#include <windows.h>
DWORD lib_win32_process_observation_parent(HANDLE process,ULONG_PTR *out_parent);
BOOL lib_win32_process_observation_retain(HANDLE source,HANDLE *out_retained);
ULONGLONG lib_win32_process_observation_created(HANDLE process);
/* Borrow process and event through unwatch. Drain callbacks before releasing either. */
BOOL lib_win32_process_observation_watch(HANDLE process,HANDLE event,HANDLE *out_wait);
void lib_win32_process_observation_unwatch(HANDLE wait);
