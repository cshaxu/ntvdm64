#include "include/wow_multibyte.h"

/* Bitmap, cursor and menu names use the system ANSI code page, independent
 * of the keyboard layout. Size the allocation including the terminator. */
int WINAPI MBToWCS(LPCSTR text, int count, LPWSTR *output, int capacity, BOOL allocate)
{
    int size;
    LPWSTR name;
    if (!text || count != -1 || capacity != -1 || !allocate) return 0;
    size = MultiByteToWideChar(CP_ACP, 0, text, -1, NULL, 0);
    if (!size) return 0;
    name = LocalAlloc(LMEM_FIXED, size * sizeof(WCHAR));
    if (!name) return 0;
    if (!MultiByteToWideChar(CP_ACP, 0, text, -1, name, size)) {
        LocalFree(name);
        return 0;
    }
    *output = name;
    return size;
}

int WINAPI WCSToMB(LPCWSTR text, int count, LPSTR *output, int capacity, BOOL allocate)
{
    int size;
    LPSTR name;
    if (!text || count != -1 || capacity != -1 || !allocate) return 0;
    size = WideCharToMultiByte(CP_ACP, 0, text, -1, NULL, 0, NULL, NULL);
    if (!size) return 0;
    name = LocalAlloc(LMEM_FIXED, size);
    if (!name) return 0;
    if (!WideCharToMultiByte(CP_ACP, 0, text, -1, name, size, NULL, NULL)) {
        LocalFree(name);
        return 0;
    }
    *output = name;
    return size;
}
