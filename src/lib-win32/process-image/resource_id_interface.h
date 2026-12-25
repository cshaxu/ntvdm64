#pragma once
#include <windows.h>
#include <string.h>

/* Compare static release versions without executing the selected image. */
static __inline DWORD lib_win32_process_image_match_version(PCWSTR path)
{
    HMODULE self,peer;
    static const WCHAR name[]=L"NTVDM_VERSION";
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
        GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,name,&self))return GetLastError();
    peer=LoadLibraryExW(path,NULL,LOAD_LIBRARY_AS_IMAGE_RESOURCE|LOAD_LIBRARY_AS_DATAFILE);
    if(!peer)return GetLastError();
    HRSRC a=FindResourceW(self,name,MAKEINTRESOURCEW(10)),b=FindResourceW(peer,name,MAKEINTRESOURCEW(10));
    DWORD n=a ? SizeofResource(self,a) : 0;
    const void *x=n ? LockResource(LoadResource(self,a)) : NULL;
    const void *y=b && n==SizeofResource(peer,b) ? LockResource(LoadResource(peer,b)) : NULL;
    BOOL match=x && y && !memcmp(x,y,n);
    FreeLibrary(peer);
    return match ? ERROR_SUCCESS : ERROR_REVISION_MISMATCH;
}
