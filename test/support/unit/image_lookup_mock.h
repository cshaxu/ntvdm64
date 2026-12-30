#pragma once
#ifdef NTVDM_COMMAND_CAPTURE_UNIT
#include <nt.h>
BOOL WINAPI ntvdm_exe_test_binary_type(PCWSTR,DWORD *);
DWORD WINAPI ntvdm_exe_test_attributes(PCWSTR);
#define GetBinaryTypeW ntvdm_exe_test_binary_type
#define GetFileAttributesW ntvdm_exe_test_attributes
#else
#include <windows.h>
DWORD WINAPI lib_win32_process_image_test_attributes(PCWSTR);
#define GetFileAttributesW lib_win32_process_image_test_attributes
#endif
