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
#define GetDiskFreeSpaceW compat_guest_fs_get_disk_free_space_w
#define GetVolumeInformationW compat_guest_fs_get_volume_information_w
#include "../guest-fs/guest_oem_conversion_interface.h"
