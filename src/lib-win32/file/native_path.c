#include "native_path.h"
#include <wchar.h>

DWORD common_native_application_path(PCWSTR image, PWSTR path, DWORD capacity)
{
    if (!path || !capacity) return ERROR_INVALID_PARAMETER;
    *path = 0;
    if (!image || !*image) return ERROR_INVALID_PARAMETER;
    HANDLE file = CreateFileW(image, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_DELETE,
                              NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) return GetLastError();
    DWORD n = GetFinalPathNameByHandleW(file, path, capacity, VOLUME_NAME_DOS | FILE_NAME_NORMALIZED);
    DWORD error = n ? ERROR_INSUFFICIENT_BUFFER : GetLastError();
    CloseHandle(file);
    if (!n || n >= capacity) {
        *path = 0;
        return error;
    }

    /* Use ordinary short names for MUI lookup. Leave extended long paths intact. */
    if (n < MAX_PATH && !wcsncmp(path, L"\\\\?\\", 4)) {
        if (!wcsncmp(path + 4, L"UNC\\", 4))
            wmemmove(path + 2, path + 8, n - 7);
        else if (n > 5 && path[5] == L':')
            wmemmove(path, path + 4, n - 3);
    }
    return ERROR_SUCCESS;
}
