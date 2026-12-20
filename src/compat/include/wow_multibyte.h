#ifndef WOW_MULTIBYTE_H
#define WOW_MULTIBYTE_H
#include <windows.h>

/* Resource names only. The original callers release successful results with LocalFree. */
int WINAPI MBToWCS(LPCSTR, int, LPWSTR *, int, BOOL);
int WINAPI WCSToMB(LPCWSTR, int, LPSTR *, int, BOOL);
#endif
