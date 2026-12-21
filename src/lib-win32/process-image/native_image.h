#pragma once
#include <windows.h>

/* Return supported executable metadata, never a DLL or a guessed subsystem. */
DWORD win32_native_image(PCWSTR path,DWORD *machine,DWORD *subsystem);
DWORD win32_native_process_image(HANDLE process,DWORD *machine,DWORD *subsystem);
DWORD win32_native_process_path(HANDLE process,PWSTR path,DWORD capacity);
