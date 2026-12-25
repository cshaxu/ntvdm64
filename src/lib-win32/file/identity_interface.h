#pragma once
#include <windows.h>
/* Both names are borrowed. A failed comparison clears same. */
EXTERN_C DWORD lib_win32_file_same(PCWSTR left, PCWSTR right, BOOL *out_same);
