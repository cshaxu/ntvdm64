#pragma once
#include "guest_drives.h"
#include "system_root.h"
typedef HANDLE (WINAPI *guest_create_fn)(PCWSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
typedef DWORD (*guest_select_fn)(void *,compat_guest_drives **);
typedef compat_drive_environment *(*guest_environment_fn)(void);
void compat_guest_fs_bind(compat_guest_drives *);
void compat_guest_fs_select_provider(guest_select_fn,void *);
void compat_guest_fs_drive_provider(guest_environment_fn);
void compat_guest_fs_open_provider(guest_create_fn);
BOOL compat_guest_fs_raw_disk_allowed(unsigned);
BOOL compat_guest_fs_active(void);
DWORD WINAPI guest_temp_env(PCSTR,PSTR,DWORD);
DWORD WINAPI guest_env_get(PCSTR,PSTR,DWORD);
BOOL WINAPI guest_env_set(PCSTR,PCSTR);
HANDLE WINAPI guest_open_w(PCWSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
#include <ntrtl.h>
DWORD compat_fs_GetFullPathNameW(PCWSTR,DWORD,PWSTR,PWSTR *);
DWORD compat_fs_GetCurrentDirectoryW(DWORD,PWSTR);
BOOL compat_fs_SetCurrentDirectoryW(PCWSTR);
BOOL compat_fs_SetCurrentDirectoryA(PCSTR);
BOOL compat_fs_CreateDirectoryW(PCWSTR,LPSECURITY_ATTRIBUTES);
BOOL compat_fs_CreateDirectoryA(PCSTR,LPSECURITY_ATTRIBUTES);
BOOL compat_fs_RemoveDirectoryW(PCWSTR);
BOOL compat_fs_DeleteFileW(PCWSTR);
BOOL compat_fs_DeleteFileA(PCSTR);
BOOL compat_fs_SetFileAttributesW(PCWSTR,DWORD);
BOOL compat_fs_GetBinaryTypeW(PCWSTR,PDWORD);
BOOL compat_fs_GetBinaryTypeA(PCSTR,PDWORD);
BOOL compat_fs_MoveFileExW(PCWSTR,PCWSTR,DWORD);
DWORD compat_fs_GetFileAttributesW(PCWSTR);
DWORD compat_fs_GetFileAttributesA(PCSTR);
HANDLE compat_fs_FindFirstFileW(PCWSTR,LPWIN32_FIND_DATAW);
HANDLE compat_fs_CreateFileA(PCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
UINT compat_fs_GetDriveTypeW(PCWSTR);
BOOL compat_fs_GetDiskFreeSpaceW(PCWSTR,PDWORD,PDWORD,PDWORD,PDWORD);
BOOL compat_fs_GetVolumeInformationW(PCWSTR,PWSTR,DWORD,PDWORD,PDWORD,PDWORD,PWSTR,DWORD);
DWORD compat_fs_GetShortPathNameW(PCWSTR,PWSTR,DWORD);
DWORD compat_fs_GetShortPathNameA(PCSTR,PSTR,DWORD);
UINT compat_fs_GetTempFileNameW(PCWSTR,PCWSTR,UINT,PWSTR);
UINT compat_fs_GetTempFileNameA(PCSTR,PCSTR,UINT,PSTR);
DWORD compat_fs_SearchPathW(PCWSTR,PCWSTR,PCWSTR,DWORD,PWSTR,PWSTR *);
DWORD compat_fs_GetCompressedFileSizeW(PCWSTR,PDWORD);
BOOL compat_fs_DefineDosDeviceW(DWORD,PCWSTR,PCWSTR);
DWORD compat_fs_QueryDosDeviceW(PCWSTR,PWSTR,DWORD);
BOOL guest_path_pair(PCWSTR,WCHAR *,WCHAR *);
BOOL guest_directory_pair(BYTE,WCHAR *,WCHAR *);
UINT compat_fs_GetDriveTypeA(PCSTR);
/* DOS application precedence, shared by the host launcher and guest lookup. */
static PCWSTR const guest_image_suffixes[]={L".com",L".exe",L".bat",L".pif",NULL};
PCSTR guest_executable(PCSTR,PCSTR,UINT,PWSTR);
DWORD guest_map_command(PCSTR,PCSTR,UINT,PSTR,size_t);
BOOL guest_host_ansi(PCWSTR,PSTR,int);
HANDLE compat_guest_file_create_oem(PCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
DWORD compat_fs_GetFullPathNameOem(PCSTR,DWORD,PSTR,PSTR *);
DWORD compat_fs_GetCurrentDirectoryOem(DWORD,PSTR);
BOOL compat_fs_SetCurrentDirectoryOem(PCSTR);
BOOLEAN NTAPI guest_DosPathNameToNtPathName_U(PCWSTR,PUNICODE_STRING,PWSTR *,PVOID);
ULONG NTAPI guest_GetFullPathName_U(PCWSTR,ULONG,PWSTR,PWSTR *);
