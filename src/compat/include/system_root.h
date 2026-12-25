#pragma once
#include <windows.h>
DWORD compat_guest_fs_system_root_w(PWSTR,DWORD);
DWORD compat_guest_fs_system_root_a(PSTR,DWORD);
DWORD compat_guest_fs_product_path_w(PCWSTR,PWSTR,DWORD);
DWORD compat_guest_fs_product_path_a(PCWSTR,PSTR,DWORD);
UINT __cdecl NtvdmGetWindowsDirectoryW(PWSTR,UINT);
UINT __cdecl NtvdmGetWindowsDirectoryA(PSTR,UINT);

#include <stdint.h>
uint32_t __cdecl NtvdmGetSystemDirectoryA(char *,uint32_t);
uint32_t __cdecl NtvdmGetSystemDirectoryW(wchar_t *,uint32_t);
