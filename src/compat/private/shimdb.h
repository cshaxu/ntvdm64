#pragma once
#include <windows.h>
typedef struct {
    DWORD dwWOWCompatFlags, dwWOWCompatFlagsEx, dwUserWOWCompatFlags;
    DWORD dwWOWCompatFlags2, dwWOWCompatFlagsFE, dwFlagsInfoSize;
    void *pFlagsInfo;
} NTVDM_FLAGS;
typedef struct {
    DWORD helpID, severity;
    LPCWSTR name;
    GUID id;
    DWORD tiExe;
    GUID database;
    BOOL offline, html;
    LPCWSTR chm, details;
    BOOL preserve, msi;
} APPHELP_INFO;
BOOL WINAPI ApphelpGetNTVDMInfo(LPCWSTR,LPCWSTR,LPCWSTR,LPWSTR,NTVDM_FLAGS *,APPHELP_INFO *,HANDLE *,PVOID);
BOOL WINAPI ApphelpShowDialog(APPHELP_INFO *,PHANDLE);
