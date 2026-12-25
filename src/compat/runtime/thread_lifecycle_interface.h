#pragma once
#include <windows.h>
int compat_runtime_thread_initialize(void);
__declspec(noreturn) void WINAPI opennt_exit_thread(DWORD);
#define ExitThread opennt_exit_thread
