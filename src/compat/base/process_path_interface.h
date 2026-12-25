#pragma once
#include <windows.h>
#include "lib/base/process_interface.h"

/* NULL selects the executable directory. A leaf names a sibling there. */
static __inline DWORD compat_base_image_path(PCSTR leaf,WCHAR path[MAX_PATH])
{
    char utf8[3*MAX_PATH];
    lib_status rc=leaf?lib_base_process_adjacent(utf8,sizeof utf8,leaf):
                       lib_base_process_executable_directory(utf8,sizeof utf8);
    if(rc==LIB_STATUS_NO_MEMORY)return ERROR_NOT_ENOUGH_MEMORY;
    if(rc || !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8,-1,path,MAX_PATH))return ERROR_BAD_PATHNAME;
    return ERROR_SUCCESS;
}
