/* Process-local file boundary for the tool unit drivers. Shared by the
 * fresh INI parser modules loaded inside a single batch. */
#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "lib/storage/file_interface.h"

PWSTR files_begin(unsigned *count);
void files_end(void);
BOOL files_create(PCSTR, BOOL);
BOOL files_remove(PCSTR);
BYTE *files_bytes(PCSTR, DWORD *);
BOOL files_write(PCSTR, DWORD, const void *, DWORD);
BOOL files_copy(PCSTR, PCSTR);
PCSTR files_entry(unsigned, DWORD *, BOOL *);
HANDLE files_open(PCWSTR, DWORD);
BOOL files_read(HANDLE, void *, DWORD, DWORD *);
BOOL files_append(HANDLE, const void *, DWORD, DWORD *);
BOOL files_delete(PCWSTR);
BOOL files_move(PCWSTR, PCWSTR, DWORD);
DWORD files_attributes(PCWSTR);
UINT files_temp(PCWSTR, PWSTR);

#ifndef FILES_BACKEND
#define CreateFileW(name,access,share,sa,mode,flags,template) files_open(name,mode)
#define ReadFile(file,data,length,count,overlap) files_read(file,data,length,count)
#define WriteFile(file,data,length,count,overlap) files_append(file,data,length,count)
#define DeleteFileW files_delete
#ifdef UNIT_PIF
#define GetOEMCP() 866u
#endif
#define GetFileAttributesW files_attributes
#define MoveFileExW files_move
#define GetTempFileNameW(root,prefix,id,out) files_temp(root,out)
#define FlushFileBuffers(file) ((file)!=INVALID_HANDLE_VALUE)
#define CloseHandle(file) files_close(file)
static inline BOOL files_close(HANDLE file) { return file != INVALID_HANDLE_VALUE; }
#endif
