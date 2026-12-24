#pragma once
#include <windows.h>
DWORD win32_process_observation_parent(HANDLE process,ULONG_PTR *parent);
BOOL win32_process_observation_retain(HANDLE source,HANDLE *retained);
ULONGLONG win32_process_observation_created(HANDLE process);
/* Borrow process and event through unwatch. Drain callbacks before releasing either. */
BOOL win32_process_watch(HANDLE process,HANDLE event,HANDLE *wait);
void win32_process_unwatch(HANDLE wait);
