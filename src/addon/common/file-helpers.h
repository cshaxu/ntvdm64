#pragma once
#include "lib/storage/file_interface.h"
#include "lib/types/memory_interface.h"

#ifndef FILE_HELPERS_MAX_BYTES
#define FILE_HELPERS_MAX_BYTES 16777216u
#endif

/* The utilities receive UTF-16 argv. Storage takes UTF-8 paths and raw bytes. */
typedef char storage_path[3 * 32768];
static inline BOOL storage_name(const wchar_t *path, storage_path name)
{
    return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, path, -1, name, sizeof(storage_path), NULL, NULL) != 0;
}

static inline lib_status read_text(const wchar_t *path, DWORD maximum, char **out)
{
    storage_path name;
    *out = NULL;
    if (!storage_name(path, name))
        return LIB_STATUS_IO_ERROR;
    return lib_storage_file_read_text(name, maximum, out);
}

static inline BOOL read_all(const wchar_t *path, BYTE **output, DWORD *length)
{
    storage_path name;
    void *bytes;
    lib_size count;
    *output = NULL;
    if (!storage_name(path, name) ||
        lib_storage_file_read_owned(name, FILE_HELPERS_MAX_BYTES, &bytes, &count)) return FALSE;
    *output = bytes;
    *length = (DWORD)count;
    return TRUE;
}
