#pragma once
#include "../guest-fs/guest_drives_interface.h"
#include "system_root.h"
typedef HANDLE (WINAPI *compat_guest_fs_create_fn)(PCWSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
typedef DWORD (*compat_guest_fs_select_fn)(void *,compat_guest_fs_drives **);
typedef compat_guest_fs_drive_environment *(*compat_guest_fs_environment_fn)(void);
void compat_guest_fs_bind(compat_guest_fs_drives *);
void compat_guest_fs_select_provider(compat_guest_fs_select_fn,void *);
void compat_guest_fs_drive_provider(compat_guest_fs_environment_fn);
void compat_guest_fs_open_provider(compat_guest_fs_create_fn);
BOOL compat_guest_fs_raw_disk_allowed(unsigned);
BOOL compat_guest_fs_active(void);
DWORD WINAPI compat_guest_fs_temp_env(PCSTR,PSTR,DWORD);
DWORD WINAPI compat_guest_fs_env_get(PCSTR,PSTR,DWORD);
BOOL WINAPI compat_guest_fs_env_set(PCSTR,PCSTR);
HANDLE WINAPI compat_guest_fs_open_w(PCWSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
#include "../xp-abi/ntrtl.h"
DWORD compat_guest_fs_get_full_path_name_w(PCWSTR,DWORD,PWSTR,PWSTR *);
DWORD compat_guest_fs_get_current_directory_w(DWORD,PWSTR);
BOOL compat_guest_fs_set_current_directory_w(PCWSTR);
BOOL compat_guest_fs_set_current_directory_a(PCSTR);
BOOL compat_guest_fs_create_directory_w(PCWSTR,LPSECURITY_ATTRIBUTES);
BOOL compat_guest_fs_create_directory_a(PCSTR,LPSECURITY_ATTRIBUTES);
BOOL compat_guest_fs_remove_directory_w(PCWSTR);
BOOL compat_guest_fs_delete_file_w(PCWSTR);
BOOL compat_fs_DeleteFileA(PCSTR);
BOOL compat_guest_fs_set_file_attributes_w(PCWSTR,DWORD);
BOOL compat_guest_fs_get_binary_type_w(PCWSTR,PDWORD);
BOOL compat_fs_GetBinaryTypeA(PCSTR,PDWORD);
BOOL compat_guest_fs_move_file_ex_w(PCWSTR,PCWSTR,DWORD);
DWORD compat_guest_fs_get_file_attributes_w(PCWSTR);
DWORD compat_guest_fs_get_file_attributes_a(PCSTR);
HANDLE compat_guest_fs_find_first_file_w(PCWSTR,LPWIN32_FIND_DATAW);
HANDLE compat_guest_fs_create_file_a(PCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
UINT compat_guest_fs_get_drive_type_w(PCWSTR);
BOOL compat_guest_fs_get_disk_free_space_w(PCWSTR,PDWORD,PDWORD,PDWORD,PDWORD);
BOOL compat_guest_fs_get_volume_information_w(PCWSTR,PWSTR,DWORD,PDWORD,PDWORD,PDWORD,PWSTR,DWORD);
DWORD compat_guest_fs_get_short_path_name_w(PCWSTR,PWSTR,DWORD);
DWORD compat_fs_GetShortPathNameA(PCSTR,PSTR,DWORD);
UINT compat_guest_fs_get_temp_file_name_w(PCWSTR,PCWSTR,UINT,PWSTR);
UINT compat_guest_fs_get_temp_file_name_a(PCSTR,PCSTR,UINT,PSTR);
DWORD compat_guest_fs_search_path_w(PCWSTR,PCWSTR,PCWSTR,DWORD,PWSTR,PWSTR *);
DWORD compat_guest_fs_get_compressed_file_size_w(PCWSTR,PDWORD);
BOOL compat_guest_fs_define_dos_device_w(DWORD,PCWSTR,PCWSTR);
DWORD compat_guest_fs_query_dos_device_w(PCWSTR,PWSTR,DWORD);
BOOL compat_guest_fs_path_pair(PCWSTR,WCHAR *,WCHAR *);
BOOL compat_guest_fs_directory_pair(BYTE,WCHAR *,WCHAR *);
UINT compat_guest_fs_get_drive_type_a(PCSTR);
/* DOS application precedence, shared by the host launcher and guest lookup. */
static PCWSTR const compat_guest_fs_image_suffixes[]={L".com",L".exe",L".bat",L".pif",NULL};
PCSTR compat_guest_fs_executable(PCSTR,PCSTR,UINT,PWSTR);
DWORD compat_guest_fs_map_command(PCSTR,PCSTR,UINT,PSTR,size_t);
BOOL compat_guest_fs_host_ansi(PCWSTR,PSTR,int);
HANDLE compat_guest_file_create_oem(PCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
DWORD compat_fs_GetFullPathNameOem(PCSTR,DWORD,PSTR,PSTR *);
DWORD compat_fs_GetCurrentDirectoryOem(DWORD,PSTR);
BOOL compat_fs_SetCurrentDirectoryOem(PCSTR);
BOOLEAN NTAPI compat_guest_fs_dos_path_name_to_nt_path_name_u(PCWSTR,PUNICODE_STRING,PWSTR *,PVOID);
ULONG NTAPI compat_guest_fs_get_full_path_name_u(PCWSTR,ULONG,PWSTR,PWSTR *);
