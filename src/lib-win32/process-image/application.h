#pragma once
#include <windows.h>

/* Empty output leaves shell fallback to the caller. Only a resolved compact
 * option borrows the caller's normalized command buffer. */
DWORD win32_resolve_command(PCWSTR *line,PCWSTR const *suffixes,PWSTR output,
    DWORD capacity,PWSTR normalized,size_t chars);
