#ifndef WOW_NAME_ALLOCATION_PROBE_H
#define WOW_NAME_ALLOCATION_PROBE_H
/* Forced include for the two name-owner units in the optional cost probe.
 * Actual timings use uninstrumented units; fixtures call real APIs below hooks. */
#include <windows.h>
PVOID WINAPI wow_name_probe_alloc(HANDLE, DWORD, SIZE_T);
BOOL WINAPI wow_name_probe_free(HANDLE, DWORD, PVOID);
int WINAPI wow_name_probe_query(HWND, LPWSTR, int);
BOOL WINAPI wow_name_probe_valid(HWND);
#define HeapAlloc wow_name_probe_alloc
#define HeapFree wow_name_probe_free
#define InternalGetWindowText wow_name_probe_query
#define IsWindow wow_name_probe_valid
#endif
