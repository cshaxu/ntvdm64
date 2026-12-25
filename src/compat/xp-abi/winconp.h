#pragma once
#include <windows.h>
BOOL WINAPI GetConsoleKeyboardLayoutNameA(LPSTR);
#define GetConsoleKeyboardLayoutName GetConsoleKeyboardLayoutNameA
#include "ntrtl.h"
#include "compat/console/console_win32_interface.h"
