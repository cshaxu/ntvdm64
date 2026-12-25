#pragma once
#include <windows.h>
typedef struct compat_guest_fs_drives compat_guest_fs_drives;
typedef struct { char *value[26]; } compat_guest_fs_drive_environment;
DWORD compat_guest_fs_drives_open(PCWSTR,compat_guest_fs_drives **);
DWORD compat_guest_fs_drives_clone_context(const compat_guest_fs_drives *,compat_guest_fs_drives **);
DWORD compat_guest_fs_drives_mask(const compat_guest_fs_drives *);
void compat_guest_fs_drives_close(compat_guest_fs_drives *);
DWORD compat_guest_fs_drives_subst(compat_guest_fs_drives *,unsigned,PCWSTR,DWORD);
UINT compat_guest_fs_drive_type(compat_guest_fs_drives *,PCWSTR);
