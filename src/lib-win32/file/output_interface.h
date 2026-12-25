#pragma once
#include <windows.h>

static inline BOOL lib_win32_file_write_exact(HANDLE file, const void *bytes, size_t size)
{
    DWORD written;
    return size <= MAXDWORD && WriteFile(file, bytes, (DWORD)size, &written, NULL) && written == size;
}

/* Exclusive output. Never remove a pre-existing file on failed creation. */
static inline BOOL lib_win32_file_write_exclusive(PCWSTR path, const void *bytes, DWORD size, DWORD creation, BOOL flush)
{
    HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, NULL, creation, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    BOOL ok = lib_win32_file_write_exact(file, bytes, size) && (!flush || FlushFileBuffers(file));
    BOOL closed = CloseHandle(file);
    if (!ok || (!closed && creation == CREATE_NEW)) DeleteFileW(path);
    return ok && closed;
}
