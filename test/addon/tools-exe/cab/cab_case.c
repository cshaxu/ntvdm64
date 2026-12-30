/* Keep Cabinet's real codecs and continuation callbacks. Emulate the
 * descriptors, directory enumeration and exclusive names used by CAB. */
#include "../memory_files.h"
#include <stdio.h>
#include <stdlib.h>
#include <io.h>
#include <fcntl.h>
#include <errno.h>

static struct { char path[MAX_PATH]; DWORD pos; } streams[128];

static int open_stream(int *fd, const char *name, int flags)
{
    DWORD n;
    *fd = -1;
    if (!files_bytes(name, &n)) {
        if (!(flags & _O_CREAT) || !files_create(name, FALSE)) return errno = ENOENT;
    } else if (flags & _O_EXCL) return errno = EEXIST;
    else if (flags & _O_TRUNC) {
        files_remove(name);
        if (!files_create(name, FALSE)) abort();
    }
    for (int i=1; i < (int)ARRAYSIZE(streams); ++i) {
        if (*streams[i].path) continue;
        strcpy_s(streams[i].path, MAX_PATH, name);
        streams[i].pos = 0;
        *fd = i;
        return 0;
    }
    abort();
}
static long stream_size(int fd)
{
    DWORD n;
    return files_bytes(streams[fd].path, &n) ? (long)n : -1;
}
static int read_stream(int fd, void *p, unsigned n)
{
    DWORD size;
    BYTE *data = files_bytes(streams[fd].path, &size);
    if (!data) return -1;
    DWORD pos = streams[fd].pos;
    if (pos >= size) return 0;
    n = min(n, size-pos);
    memcpy(p, data+pos, n);
    streams[fd].pos += n;
    return (int)n;
}
static int write_stream(int fd, const void *p, unsigned n)
{
    if (!files_write(streams[fd].path, streams[fd].pos, p, n)) return -1;
    streams[fd].pos += n;
    return (int)n;
}
static long seek_stream(int fd, long distance, int origin)
{
    long at = origin == SEEK_SET ? 0 : origin == SEEK_CUR ? (long)streams[fd].pos : stream_size(fd);
    if (distance < -at || distance > LONG_MAX-at) return -1;
    streams[fd].pos = (DWORD)(at+distance);
    return at+distance;
}
static unsigned temp_name(PCSTR dir, PSTR name)
{
    static unsigned counter;
    return sprintf_s(name, MAX_PATH, "%s\\temp%u", dir, ++counter)>0 && files_create(name, FALSE);
}

static char filter[MAX_PATH];
static unsigned cursor;
static BOOL find_next(WIN32_FIND_DATAA *info)
{
    PCSTR name;
    BOOL folder;
    DWORD n;
    while ((name = files_entry(cursor++, &n, &folder))) {
        if (_strnicmp(name, filter, strlen(filter))) continue;
        name += strlen(filter);
        if (!*name || strchr(name, '\\')) continue;
        memset(info, 0, sizeof *info);
        info->dwFileAttributes = folder ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE;
        info->nFileSizeLow = n;
        info->ftLastWriteTime.dwHighDateTime = 0x01d80000;
        strcpy_s(info->cFileName, MAX_PATH, name);
        return TRUE;
    }
    SetLastError(ERROR_NO_MORE_FILES);
    return FALSE;
}
static HANDLE find_first(PCSTR pattern, WIN32_FIND_DATAA *info)
{
    strcpy_s(filter, MAX_PATH, pattern);
    *strrchr(filter, '*') = 0;
    cursor = 0;
    return find_next(info) ? filter : INVALID_HANDLE_VALUE;
}

#define _sopen_s(out,name,flags,share,mode) ((void)(mode),open_stream(out,name,flags))
#define _filelength stream_size
#define _close(fd) (streams[fd].path[0]=0,0)
#define _read read_stream
#define _write write_stream
#define _lseek seek_stream
#define remove(path) (files_remove(path)?0:-1)
#define GetTempFileNameA(dir,prefix,id,name) temp_name(dir,name)
#define DeleteFileA files_remove
#define CopyFileA(from,to,exclusive) files_copy(from,to)
#define CreateDirectoryA(dir,security) files_create(dir,TRUE)
#define FindFirstFileA find_first
#define FindNextFileA(handle,info) find_next(info)
#define FindClose(handle) ((void)(handle))
/* The manifest is display output, distinct from packed binary data. */
#define fopen_s(file,name,mode) (*(file)=stdout,0)
#define fclose(file) fflush(file)
#define main cab_main
#include "addon/tools-exe/cab/cab.c"
#undef main

int wmain(int argc, wchar_t **argv)
{
    char words[32][MAX_PATH], *args[33] = {0};
    if (argc > 32) abort();
    for (int i = 0; i < argc; ++i) {
        args[i] = words[i];
        if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, argv[i], -1, args[i], MAX_PATH, NULL, NULL))
            abort();
    }
    return cab_main(argc, args);
}
