#pragma once
#include "../xp-abi/ntrtl.h"
#include "../guest-fs/guest_drives_interface.h"
#include "system_root.h"
typedef HANDLE (WINAPI *compat_guest_fs_create_fn)(PCWSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
typedef compat_guest_fs_drive_environment *(*compat_guest_fs_environment_fn)(void);
void compat_guest_fs_drive_provider(compat_guest_fs_environment_fn);
void compat_guest_fs_open_provider(compat_guest_fs_create_fn);
BOOL compat_guest_fs_raw_disk_allowed(unsigned);
DWORD WINAPI compat_guest_fs_env_get(PCSTR,PSTR,DWORD);
BOOL WINAPI compat_guest_fs_env_set(PCSTR,PCSTR);
HANDLE WINAPI compat_guest_fs_open_w(PCWSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
BOOL compat_guest_fs_directory(BYTE,PWSTR);
HANDLE compat_guest_fs_create_file_a(PCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
BOOL compat_guest_fs_get_disk_free_space_w(PCWSTR,PDWORD,PDWORD,PDWORD,PDWORD);
BOOL compat_guest_fs_get_volume_information_w(PCWSTR,PWSTR,DWORD,PDWORD,PDWORD,PDWORD,PWSTR,DWORD);
BOOL compat_guest_fs_define_dos_device_w(DWORD,PCWSTR,PCWSTR);
/* DOS application precedence, shared by the host launcher and guest lookup. */
static PCWSTR const compat_guest_fs_image_suffixes[]={L".com",L".exe",L".bat",L".pif",NULL};
PCSTR compat_guest_fs_executable(PCSTR,PCSTR,UINT,PWSTR);
BOOL compat_guest_fs_host_ansi(PCWSTR,PSTR,int);
