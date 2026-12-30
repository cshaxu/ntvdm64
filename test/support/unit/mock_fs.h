#pragma once
#define WIN32_LEAN_AND_MEAN
#include <nt.h>

HANDLE WINAPI unit_open(PCWSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
BOOL unit_read(HANDLE,void *,DWORD,PDWORD,LPOVERLAPPED);
BOOL unit_write(HANDLE,const void *,DWORD,PDWORD,LPOVERLAPPED);
BOOL unit_close(HANDLE);
BOOL unit_inherit(HANDLE,PDWORD);
BOOL unit_directory(PCWSTR,LPSECURITY_ATTRIBUTES);
BOOL unit_remove(PCWSTR);
BOOL unit_move(PCWSTR,PCWSTR,DWORD);
DWORD unit_attributes(PCWSTR);
void unit_witness(PCWSTR);
DWORD unit_search(PCWSTR,PCWSTR,PCWSTR,DWORD,PWSTR,PWSTR *);
BOOL unit_set(PCWSTR,DWORD);
DWORD unit_short(PCWSTR,PWSTR,DWORD);
UINT unit_temp(PCWSTR,PCWSTR,UINT,PWSTR);
HANDLE unit_find(PCWSTR,WIN32_FIND_DATAW *);
BOOL unit_profile(PCWSTR,PCWSTR,PCWSTR,PCWSTR);
DWORD unit_section(PCWSTR,PWSTR,DWORD,PCWSTR);
BOOL unit_volume(PCWSTR,PWSTR,DWORD);
BOOL unit_info(PCWSTR,PWSTR,DWORD,PDWORD,PDWORD,PDWORD,PWSTR,DWORD);

#ifndef UNIT_FS_DECLARATIONS_ONLY
#define CreateFileW unit_open
#define ReadFile unit_read
#define WriteFile unit_write
#define CloseHandle unit_close
#define GetHandleInformation unit_inherit
#define CreateDirectoryW unit_directory
#define RemoveDirectoryW unit_remove
#define DeleteFileW unit_remove
#define GetFileAttributesW unit_attributes
#define SearchPathW unit_search
#define SetFileAttributesW unit_set
#define MoveFileW(from,to) unit_move(from,to,0)
#define MoveFileExW unit_move
#define GetShortPathNameW unit_short
#define GetTempFileNameW unit_temp
#define FindFirstFileW unit_find
#define FindClose unit_close
#define WritePrivateProfileStringW unit_profile
#define GetPrivateProfileSectionW unit_section
#define GetVolumePathNameW unit_volume
#define GetVolumeInformationW unit_info
#endif
