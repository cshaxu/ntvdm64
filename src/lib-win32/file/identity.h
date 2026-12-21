#pragma once
#include <windows.h>
/* Both names are borrowed. A failed comparison clears same. */
EXTERN_C DWORD win32_file_same(PCWSTR left, PCWSTR right, BOOL *same);
