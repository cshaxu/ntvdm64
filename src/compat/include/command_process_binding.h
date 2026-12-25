#pragma once
#include "../command/command_process_interface.h"
BOOL __cdecl compat_command_set_std_handle(DWORD,HANDLE);
BOOL __cdecl compat_command_create_process_a(LPCSTR,LPSTR,LPSECURITY_ATTRIBUTES,LPSECURITY_ATTRIBUTES,BOOL,DWORD,LPVOID,LPCSTR,LPSTARTUPINFOA,LPPROCESS_INFORMATION);
#undef SetStdHandle
#undef CreateProcess
#define SetStdHandle compat_command_set_std_handle
#define CreateProcess compat_command_create_process_a
