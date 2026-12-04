#define WIN32_LEAN_AND_MEAN
#include "include/guest_oem.h"

#include "include/guest_fs.h"

HANDLE WINAPI compat_guest_file_create_oem(LPCSTR input,DWORD access,DWORD sharing,
    LPSECURITY_ATTRIBUTES security,DWORD disposition,DWORD attributes,HANDLE template_file)
{
    PWSTR path=compat_guest_file_name_to_wide(input,CP_OEMCP);
    HANDLE result;
    DWORD error;
    if(!path)return INVALID_HANDLE_VALUE;
    result=compat_guest_fs_open(path,access,sharing,security,disposition,attributes,
        template_file,TRUE);
    error=GetLastError();
    HeapFree(GetProcessHeap(),0,path);SetLastError(error);
    return result;
}
