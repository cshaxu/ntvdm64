#pragma once
#include <windows.h>

/* Empty output leaves shell fallback to the caller. Only a resolved compact
 * option borrows the caller's normalized command buffer. */
DWORD lib_win32_process_image_resolve_command(PCWSTR *line,PCWSTR const *suffixes,PWSTR out_path,
    DWORD capacity,PWSTR out_normalized,size_t chars);
