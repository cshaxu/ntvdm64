#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>
#include <stdio.h>

/* The public Lib tests retain their own allocator and fault injections.
 * Redirect only their last call to the CRT or the platform file handle. */
FILE *unit_tmpfile(void);
FILE *unit_fopen(const char *,const char *);
FILE *unit_wfopen(PCWSTR,PCWSTR);
int unit_fclose(FILE *);
size_t unit_fread(void *,size_t,size_t,FILE *);
size_t unit_fwrite(const void *,size_t,size_t,FILE *);
int unit_flush(FILE *);
int unit_ferror(FILE *);
int unit_fgetc(FILE *);
int unit_seek(FILE *,__int64,int);
__int64 unit_tell(FILE *);
int unit_remove_name(const char *);
int unit_remove_wide(PCWSTR);
HANDLE unit_open_stream(PCWSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
int unit_fd(intptr_t,int);
FILE *unit_fdopen(int,const char *);
#define tmpfile unit_tmpfile
#define fopen unit_fopen
#define _wfopen unit_wfopen
#define fclose unit_fclose
#define fread unit_fread
#define fwrite unit_fwrite
#define fflush unit_flush
#define ferror unit_ferror
#define fgetc unit_fgetc
#define rewind(file) ((void)unit_seek(file,0,SEEK_SET))
#define fseek unit_seek
#define ftell unit_tell
#define _fseeki64 unit_seek
#define _ftelli64 unit_tell
#define remove unit_remove_name
#define _wremove unit_remove_wide
#define CreateFileW unit_open_stream
#define _open_osfhandle unit_fd
#define _fdopen unit_fdopen
