#ifndef COMPAT_GUEST_OEM_H
#define COMPAT_GUEST_OEM_H
#include "guest_drives.h"

HANDLE WINAPI compat_guest_file_create_oem(LPCSTR,DWORD,DWORD,
    LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
#endif
