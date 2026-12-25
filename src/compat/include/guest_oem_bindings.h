#pragma once
#include "guest_fs.h"
#define GetWindowsDirectoryW NtvdmGetWindowsDirectoryW
#define GetSystemDirectoryW NtvdmGetSystemDirectoryW
#define CreateFileW compat_guest_fs_open_w
NTSYSAPI ULONG NTAPI RtlUnicodeStringToOemSize(PCUNICODE_STRING);
NTSYSAPI PVOID NTAPI RtlAllocateHeap(PVOID,ULONG,SIZE_T);
#ifndef ARGUMENT_PRESENT
#define ARGUMENT_PRESENT(arg) ((arg)!=NULL)
#endif

NTSYSAPI VOID NTAPI RtlAcquirePebLock(void);
NTSYSAPI VOID NTAPI RtlReleasePebLock(void);
NTSYSAPI BOOLEAN NTAPI RtlEqualUnicodeString(PCUNICODE_STRING,PCUNICODE_STRING,BOOLEAN);
#ifdef _M_IX86
typedef struct {UNICODE_STRING DosPath;HANDLE Handle;} CURDIR,*PCURDIR;
typedef struct {BYTE before[0x24];CURDIR CurrentDirectory;} compat_guest_fs_oem_params;
typedef struct {BYTE before[FIELD_OFFSET(PEB,ProcessParameters)];compat_guest_fs_oem_params *ProcessParameters;} compat_guest_fs_oem_peb;
#undef NtCurrentPeb
#define NtCurrentPeb() ((compat_guest_fs_oem_peb *)NtCurrentTeb()->ProcessEnvironmentBlock)
#endif
#define CreateDirectoryW compat_guest_fs_create_directory_w
#define RemoveDirectoryW compat_guest_fs_remove_directory_w
#define DeleteFileW compat_guest_fs_delete_file_w
#define SetFileAttributesW compat_guest_fs_set_file_attributes_w
#define MoveFileExW compat_guest_fs_move_file_ex_w
#define GetFileAttributesW compat_guest_fs_get_file_attributes_w
#define FindFirstFileW compat_guest_fs_find_first_file_w
#define GetDriveTypeW compat_guest_fs_get_drive_type_w
#define GetDiskFreeSpaceW compat_guest_fs_get_disk_free_space_w
#define GetVolumeInformationW compat_guest_fs_get_volume_information_w
#define GetShortPathNameW compat_guest_fs_get_short_path_name_w
#define GetTempFileNameW compat_guest_fs_get_temp_file_name_w
#define SearchPathW compat_guest_fs_search_path_w
#include "../guest-fs/guest_oem_conversion_interface.h"
