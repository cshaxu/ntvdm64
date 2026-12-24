#pragma once
#include <windows.h>

/* Exclusive output. Never remove a pre-existing file on failed creation. */
static inline BOOL win32_write_exclusive(PCWSTR path, const void *bytes, DWORD size, DWORD creation, BOOL flush)
{
    HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, NULL, creation, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    DWORD written;
    BOOL ok = WriteFile(file, bytes, size, &written, NULL) && written == size && (!flush || FlushFileBuffers(file));
    BOOL closed = CloseHandle(file);
    if (!ok || (!closed && creation == CREATE_NEW)) DeleteFileW(path);
    return ok && closed;
}
