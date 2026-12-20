#ifndef COMPAT_GUEST_FILES_H
#define COMPAT_GUEST_FILES_H
#include "guest_drives.h"
/* Resolved backing name. Release with compat_guest_drives_free. */
PWSTR compat_guest_host_path(compat_guest_drives *,PCWSTR);

/* Win32-style path result contracts. Returned strings always use guest drive
 * names, never host native backing paths. Required sizes include the NUL;
 * successful lengths exclude it. file_part is inside the supplied buffer. */
DWORD compat_guest_full_path(compat_guest_drives *,PCWSTR,DWORD,PWSTR,PWSTR *);
/* Explicit search list only. NULL is rejected rather than interpreted as a
 * host default list. Caller must supply the selected guest search policy. */
DWORD compat_guest_search_path_list(compat_guest_drives *,PCWSTR,PCWSTR,PCWSTR,
    DWORD,PWSTR,PWSTR *);
DWORD compat_guest_current_directory(compat_guest_drives *,DWORD,PWSTR);
DWORD compat_guest_short_path(compat_guest_drives *,PCWSTR,PWSTR,DWORD);

/* Guest filesystem adapters, with explicit instance ownership. Handle-only
 * ReadFile/WriteFile/FindNextFile/CloseHandle retain their ordinary Win32 ABI.
 * Device dispatch and trusted internal package loading are separate callers. */
typedef HANDLE (WINAPI *compat_guest_open_provider)(LPCWSTR,DWORD,DWORD,
    LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
UINT compat_guest_temp_name(compat_guest_drives *,PCWSTR,PCWSTR,UINT,PWSTR);
/* Guest DOS cross-drive/same-name rules remain with its original caller. */
BOOL compat_guest_file_move(compat_guest_drives *,PCWSTR,PCWSTR,DWORD);
UINT compat_guest_drive_type(compat_guest_drives *,PCWSTR);
BOOL compat_guest_drive_space(compat_guest_drives *,PCWSTR,LPDWORD,LPDWORD,LPDWORD,LPDWORD);
BOOL compat_guest_volume_information(compat_guest_drives *,PCWSTR,LPWSTR,DWORD,
    LPDWORD,LPDWORD,LPDWORD,LPWSTR,DWORD);
#endif
