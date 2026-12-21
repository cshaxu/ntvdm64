#pragma once
#include <windows.h>
BOOL WINAPI GetConsoleKeyboardLayoutNameA(LPSTR);
#define GetConsoleKeyboardLayoutName GetConsoleKeyboardLayoutNameA
#include "ntrtl.h"
#include "compat/include/console_win32.h"
