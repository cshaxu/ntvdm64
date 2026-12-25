#pragma once
#include <windows.h>
#include <wchar.h>

static __inline BOOL lib_win32_process_image_has_extension(PCWSTR path)
{
    PCWSTR dot=wcsrchr(path,L'.');
    return dot && !wcspbrk(dot,L"\\/");
}

/* Explicit paths bypass PATH. The caller selects suffixes in priority order. */
DWORD lib_win32_process_image_find_program(PCWSTR image,PCWSTR const *suffixes,PWSTR out_path,DWORD capacity);
