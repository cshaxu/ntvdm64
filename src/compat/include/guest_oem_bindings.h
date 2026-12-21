#pragma once
#include "guest_fs.h"
#define GetWindowsDirectoryW NtvdmGetWindowsDirectoryW
#define GetSystemDirectoryW NtvdmGetSystemDirectoryW
#define CreateFileW guest_open_w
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
typedef struct {BYTE before[0x24];CURDIR CurrentDirectory;} guest_oem_params;
typedef struct {BYTE before[FIELD_OFFSET(PEB,ProcessParameters)];guest_oem_params *ProcessParameters;} guest_oem_peb;
#undef NtCurrentPeb
#define NtCurrentPeb() ((guest_oem_peb *)NtCurrentTeb()->ProcessEnvironmentBlock)
#endif
#define CreateDirectoryW compat_fs_CreateDirectoryW
#define RemoveDirectoryW compat_fs_RemoveDirectoryW
#define DeleteFileW compat_fs_DeleteFileW
#define SetFileAttributesW compat_fs_SetFileAttributesW
#define MoveFileExW compat_fs_MoveFileExW
#define GetFileAttributesW compat_fs_GetFileAttributesW
#define FindFirstFileW compat_fs_FindFirstFileW
#define GetDriveTypeW compat_fs_GetDriveTypeW
#define GetDiskFreeSpaceW compat_fs_GetDiskFreeSpaceW
#define GetVolumeInformationW compat_fs_GetVolumeInformationW
#define GetShortPathNameW compat_fs_GetShortPathNameW
#define GetTempFileNameW compat_fs_GetTempFileNameW
#define SearchPathW compat_fs_SearchPathW
#include "guest_oem_conversion.h"
