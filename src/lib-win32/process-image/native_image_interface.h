#pragma once
#include <windows.h>

/* Return supported executable metadata, never a DLL or a guessed subsystem. */
DWORD lib_win32_process_image_native_image(PCWSTR path,DWORD *out_machine,DWORD *out_subsystem);
DWORD lib_win32_process_image_native_process_image(HANDLE process,DWORD *out_machine,DWORD *out_subsystem);
DWORD lib_win32_process_image_native_process_path(HANDLE process,PWSTR out_path,DWORD capacity);
