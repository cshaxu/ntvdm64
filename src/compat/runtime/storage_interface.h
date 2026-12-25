#pragma once
#include <windows.h>
#include "lib/storage/file_interface.h"
#include "lib/types/memory_interface.h"

/* Convert only the path. Release names and returned buffers with lib_release. */
static inline char *compat_runtime_storage_name(PCWSTR path)
{
    int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, path, -1, NULL, 0, NULL, NULL);
    char *name = n ? lib_allocate(n) : NULL;
    if (name && WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, path, -1, name, n, NULL, NULL)) return name;
    lib_release(name);
    return NULL;
}

static inline char *compat_runtime_storage_name_a(PCSTR path)
{
    int n = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, path, -1, NULL, 0);
    WCHAR *wide = n ? lib_allocate(n * sizeof(*wide)) : NULL;
    char *name = wide && MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, path, -1, wide, n) ? compat_runtime_storage_name(wide) : NULL;
    lib_release(wide);
    return name;
}

static inline lib_status compat_runtime_win32_read_text(PCWSTR path, DWORD maximum, char **out)
{
    char *name = compat_runtime_storage_name(path);
    if (!name) { *out = NULL; return LIB_STATUS_IO_ERROR; }
    lib_status status = lib_storage_file_read_text(name, maximum, out);
    lib_release(name);
    return status;
}

static inline BOOL compat_runtime_storage_bytes(char *name, DWORD maximum, BYTE **out, DWORD *size)
{
    void *bytes;
    lib_size count;
    lib_status status = lib_storage_file_read_owned(name, maximum, &bytes, &count);
    lib_release(name);
    *out = bytes;
    *size = (DWORD)count;
    return status == LIB_STATUS_OK;
}

static inline BOOL compat_runtime_win32_read_all(PCWSTR path, DWORD maximum, BYTE **out, DWORD *size)
{ return compat_runtime_storage_bytes(compat_runtime_storage_name(path), maximum, out, size); }

static inline BOOL compat_runtime_win32_read_all_a(PCSTR path, DWORD maximum, BYTE **out, DWORD *size)
{ return compat_runtime_storage_bytes(compat_runtime_storage_name_a(path), maximum, out, size); }

static inline BOOL compat_runtime_win32_write_all_a(PCSTR path, const void *bytes, size_t size)
{
    char *name = compat_runtime_storage_name_a(path);
    lib_status status = lib_storage_file_write_all(name, bytes, size);
    lib_release(name);
    return status == LIB_STATUS_OK;
}
