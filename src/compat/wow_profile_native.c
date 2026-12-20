#include "include/wow_profile_native.h"

/* ADAPTER-WOW-042: queue.c reads only PMAP_IMECOMPAT in the native view. */
HANDLE WINAPI wow_profile_open_key(PUNICODE_STRING user, UINT section, ACCESS_MASK access, PDWORD policy)
{
    HKEY key=NULL;
    if (policy) {
        DWORD requested = *policy;
        *policy = 0;
        if (requested) return NULL;
    }
    if (user || access != KEY_READ || section != 31) return NULL;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
            L"Software\\Microsoft\\Windows NT\\CurrentVersion\\IME Compatibility",
            0, KEY_READ | KEY_WOW64_64KEY, &key) != ERROR_SUCCESS) return NULL;
    return key;
}

