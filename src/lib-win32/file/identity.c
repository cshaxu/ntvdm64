#include "identity.h"

DWORD win32_file_same(PCWSTR left, PCWSTR right, BOOL *same)
{
    BY_HANDLE_FILE_INFORMATION a, b;
    if (!same) return ERROR_INVALID_PARAMETER;
    *same = FALSE;
    if (!left || !right) return ERROR_INVALID_PARAMETER;

    /* Keep the first file open until both IDs are sampled to prevent reuse. */
    const DWORD share = FILE_SHARE_READ | FILE_SHARE_DELETE;
    HANDLE first = CreateFileW(left, FILE_READ_ATTRIBUTES, share, NULL, OPEN_EXISTING, 0, NULL);
    if (first == INVALID_HANDLE_VALUE) return GetLastError();
    HANDLE second = CreateFileW(right, FILE_READ_ATTRIBUTES, share, NULL, OPEN_EXISTING, 0, NULL);
    DWORD error = ERROR_SUCCESS;
    if (second == INVALID_HANDLE_VALUE || !GetFileInformationByHandle(first, &a) ||
        !GetFileInformationByHandle(second, &b))
        error = GetLastError();
    else
        *same = a.dwVolumeSerialNumber == b.dwVolumeSerialNumber &&
                a.nFileIndexHigh == b.nFileIndexHigh && a.nFileIndexLow == b.nFileIndexLow;
    if (second != INVALID_HANDLE_VALUE) CloseHandle(second);
    CloseHandle(first);
    return error;
}
