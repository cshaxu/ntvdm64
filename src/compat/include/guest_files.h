#ifndef COMPAT_GUEST_FILES_H
#define COMPAT_GUEST_FILES_H
#include "guest_drives.h"
/* Caller chooses ANSI/OEM explicitly; returned name uses the process heap. */
PWSTR compat_guest_file_name_to_wide(PCSTR,UINT);
BOOL compat_guest_binary_type(compat_guest_drives *,PCWSTR,LPDWORD);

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
/* NULL context keeps native paths. Provider is invoked only after resolution;
 * device dispatch and the OEM access retry use the same selected path. */
HANDLE compat_guest_file_open(compat_guest_drives *,compat_guest_open_provider,
    PCWSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE,BOOL);
HANDLE compat_guest_file_create(compat_guest_drives *,PCWSTR,DWORD,DWORD,
    LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
BOOL compat_guest_file_delete(compat_guest_drives *,PCWSTR);
/* Create an inheritable scratch file in an existing guest directory. The
 * returned name stays in the guest namespace; the handle addresses its mapped
 * backing file. Caller closes the handle, deletes through this instance and
 * releases the name with compat_guest_drives_free. No host-temp fallback. */
DWORD compat_guest_temp_create(compat_guest_drives *,PCWSTR,PWSTR *,HANDLE *);
UINT compat_guest_temp_name(compat_guest_drives *,PCWSTR,PCWSTR,UINT,PWSTR);
/* Guest DOS cross-drive/same-name rules remain with its original caller. */
BOOL compat_guest_file_move(compat_guest_drives *,PCWSTR,PCWSTR,DWORD);
BOOL compat_guest_file_attributes_set(compat_guest_drives *,PCWSTR,DWORD);
DWORD compat_guest_file_attributes_get(compat_guest_drives *,PCWSTR);
BOOL compat_guest_directory_create(compat_guest_drives *,PCWSTR,LPSECURITY_ATTRIBUTES);
BOOL compat_guest_directory_remove(compat_guest_drives *,PCWSTR);
HANDLE compat_guest_file_find_first(compat_guest_drives *,PCWSTR,LPWIN32_FIND_DATAW);
UINT compat_guest_drive_type(compat_guest_drives *,PCWSTR);
BOOL compat_guest_drive_space(compat_guest_drives *,PCWSTR,LPDWORD,LPDWORD,LPDWORD,LPDWORD);
BOOL compat_guest_volume_information(compat_guest_drives *,PCWSTR,LPWSTR,DWORD,
    LPDWORD,LPDWORD,LPDWORD,LPWSTR,DWORD);
#endif
