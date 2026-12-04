#ifndef COMPAT_GUEST_FILE_BINDINGS_W_H
#define COMPAT_GUEST_FILE_BINDINGS_W_H
/* Selected guest-name producers only, after native declarations. The common
 * open provider retains console handling; host-resource units stay unbound. */
#include "guest_fs.h"
#ifdef CreateFileW
#undef CreateFileW
#endif
#define CreateFileW compat_fs_CreateFileW
#define MoveFileW compat_fs_MoveFileW
#define DefineDosDeviceW compat_fs_DefineDosDeviceW
#define QueryDosDeviceW compat_fs_QueryDosDeviceW
#define DeleteFileW compat_fs_DeleteFileW
#define GetFileAttributesW compat_fs_GetFileAttributesW
#define SetFileAttributesW compat_fs_SetFileAttributesW
#define CreateDirectoryW compat_fs_CreateDirectoryW
#define RemoveDirectoryW compat_fs_RemoveDirectoryW
#define FindFirstFileW compat_fs_FindFirstFileW
#define MoveFileExW compat_fs_MoveFileExW
#define GetDriveTypeW compat_fs_GetDriveTypeW
#define GetDiskFreeSpaceW compat_fs_GetDiskFreeSpaceW
#define GetVolumeInformationW compat_fs_GetVolumeInformationW
#define GetShortPathNameW compat_fs_GetShortPathNameW
#define GetTempFileNameW compat_fs_GetTempFileNameW
#define SearchPathW compat_fs_SearchPathW
#endif
