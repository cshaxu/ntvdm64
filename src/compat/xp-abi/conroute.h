#pragma once
#include <windows.h>
#define VDM_IS_ICONIC 2
BOOL WINAPI VDMConsoleOperation(DWORD,LPVOID);
HANDLE WINAPI GetConsoleInputWaitHandle(void);
