#pragma once
#include "command_process.h"
BOOL __cdecl opennt_command_set_std_handle(DWORD,HANDLE);
BOOL __cdecl opennt_command_create_process_a(LPCSTR,LPSTR,LPSECURITY_ATTRIBUTES,LPSECURITY_ATTRIBUTES,BOOL,DWORD,LPVOID,LPCSTR,LPSTARTUPINFOA,LPPROCESS_INFORMATION);
#undef SetStdHandle
#undef CreateProcess
#define SetStdHandle opennt_command_set_std_handle
#define CreateProcess opennt_command_create_process_a
