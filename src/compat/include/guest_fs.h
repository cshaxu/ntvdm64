#ifndef COMPAT_GUEST_FS_H
#define COMPAT_GUEST_FS_H
#include "guest_files.h"

/* Process default is installed before producers start and removed after join.
 * Context is borrowed. This is not permission to change it concurrently with
 * active callers; VM-specific dispatch must provide a properly scoped context. */
void compat_guest_fs_bind(compat_guest_drives *);
/* Selector installed before producers and removed after retirement. A failed
 * selection never means no mapping; returned context is a synchronous borrow. */
typedef DWORD (*compat_guest_context_selector)(void *,compat_guest_drives **);
void compat_guest_fs_select_provider(compat_guest_context_selector,void *);
DWORD compat_guest_fs_select_context(compat_guest_drives **);
BOOL compat_guest_fs_active(void);
/* Zero-based logical drive; never opens storage. Includes private SUBST. */
BOOL compat_guest_fs_raw_disk_allowed(unsigned);
BOOL WINAPI compat_fs_GetBinaryTypeW(LPCWSTR,LPDWORD);
BOOL WINAPI compat_fs_GetBinaryTypeA(LPCSTR,LPDWORD);
DWORD WINAPI compat_fs_SearchPathW(LPCWSTR,LPCWSTR,LPCWSTR,DWORD,LPWSTR,LPWSTR *);
/* Installed before producers start; NULL restores the native provider. */
void compat_guest_fs_open_provider(compat_guest_open_provider);
HANDLE compat_guest_fs_open(LPCWSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,
    DWORD,DWORD,HANDLE,BOOL dos_read_attributes);
HANDLE WINAPI compat_fs_CreateFileW(LPCWSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,
    DWORD,DWORD,HANDLE);
BOOL WINAPI compat_fs_DeleteFileW(LPCWSTR name);
DWORD WINAPI compat_fs_GetFileAttributesW(LPCWSTR name);
BOOL WINAPI compat_fs_SetFileAttributesW(LPCWSTR name,DWORD attributes);
BOOL WINAPI compat_fs_CreateDirectoryW(LPCWSTR name,LPSECURITY_ATTRIBUTES security);
BOOL WINAPI compat_fs_RemoveDirectoryW(LPCWSTR name);
HANDLE WINAPI compat_fs_FindFirstFileW(LPCWSTR name,LPWIN32_FIND_DATAW data);
BOOL WINAPI compat_fs_MoveFileW(LPCWSTR source,LPCWSTR target);
BOOL WINAPI compat_fs_MoveFileExW(LPCWSTR source,LPCWSTR target,DWORD flags);
DWORD WINAPI compat_fs_GetFullPathNameW(LPCWSTR name,DWORD capacity,LPWSTR output,LPWSTR *part);
DWORD WINAPI compat_fs_GetShortPathNameW(LPCWSTR name,LPWSTR output,DWORD capacity);
DWORD WINAPI compat_fs_GetCurrentDirectoryW(DWORD capacity,LPWSTR output);
UINT WINAPI compat_fs_GetDriveTypeW(LPCWSTR root);
BOOL WINAPI compat_fs_GetDiskFreeSpaceW(LPCWSTR root,LPDWORD sectors,LPDWORD bytes,LPDWORD available,LPDWORD total);
DWORD WINAPI compat_fs_GetLogicalDrives(void);
BOOL WINAPI compat_fs_SetCurrentDirectoryW(LPCWSTR);
HANDLE WINAPI compat_fs_CreateFileA(LPCSTR name,DWORD access,DWORD sharing,LPSECURITY_ATTRIBUTES security,DWORD disposition,DWORD flags,HANDLE template_file);
BOOL WINAPI compat_fs_DeleteFileA(LPCSTR name);
DWORD WINAPI compat_fs_GetFileAttributesA(LPCSTR name);
BOOL WINAPI compat_fs_SetFileAttributesA(LPCSTR name,DWORD attributes);
BOOL WINAPI compat_fs_CreateDirectoryA(LPCSTR name,LPSECURITY_ATTRIBUTES security);
BOOL WINAPI compat_fs_RemoveDirectoryA(LPCSTR name);
BOOL WINAPI compat_fs_SetCurrentDirectoryA(LPCSTR name);
BOOL WINAPI compat_fs_MoveFileExA(LPCSTR,LPCSTR,DWORD);
UINT WINAPI compat_fs_GetTempFileNameW(LPCWSTR,LPCWSTR,UINT,LPWSTR);
UINT WINAPI compat_fs_GetTempFileNameA(LPCSTR,LPCSTR,UINT,LPSTR);
DWORD WINAPI compat_fs_GetFullPathNameA(LPCSTR,DWORD,LPSTR,LPSTR *);
DWORD WINAPI compat_fs_GetShortPathNameA(LPCSTR,LPSTR,DWORD);
DWORD WINAPI compat_fs_GetCurrentDirectoryA(DWORD,LPSTR);
DWORD WINAPI compat_fs_GetFullPathNameOem(LPCSTR,DWORD,LPSTR,LPSTR *);
DWORD WINAPI compat_fs_GetCurrentDirectoryOem(DWORD,LPSTR);
BOOL WINAPI compat_fs_SetCurrentDirectoryOem(LPCSTR);
BOOL WINAPI compat_fs_GetVolumeInformationW(LPCWSTR,LPWSTR,DWORD,LPDWORD,
    LPDWORD,LPDWORD,LPWSTR,DWORD);
ULONG NTAPI compat_fs_RtlGetFullPathName_U(PCWSTR,ULONG,PWSTR,PWSTR *);
DWORD WINAPI compat_fs_QueryDosDeviceW(LPCWSTR,LPWSTR,DWORD);
BOOL WINAPI compat_fs_DefineDosDeviceW(DWORD,LPCWSTR,LPCWSTR);
#endif
