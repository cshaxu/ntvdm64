#pragma once
#include <windows.h>
typedef struct compat_guest_drives compat_guest_drives;
typedef struct { char *value[26]; } compat_drive_environment;
DWORD compat_guest_drives_open(PCWSTR,compat_guest_drives **);
DWORD compat_guest_drives_clone_context(const compat_guest_drives *,compat_guest_drives **);
DWORD compat_guest_drives_mask(const compat_guest_drives *);
void compat_guest_drives_close(compat_guest_drives *);
DWORD compat_guest_drives_subst(compat_guest_drives *,unsigned,PCWSTR,DWORD);
UINT compat_guest_drive_type(compat_guest_drives *,PCWSTR);
