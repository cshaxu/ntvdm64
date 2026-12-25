#pragma once
#include <windows.h>
int compat_runtime_thread_initialize(void);
__declspec(noreturn) void WINAPI compat_runtime_exit_thread(DWORD);
#define ExitThread compat_runtime_exit_thread
