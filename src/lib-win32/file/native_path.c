#include "native_path_interface.h"
#include <wchar.h>

DWORD lib_win32_file_native_application_path(PCWSTR image, PWSTR out_path, DWORD capacity)
{
    if (!out_path || !capacity) return ERROR_INVALID_PARAMETER;
    *out_path = 0;
    if (!image || !*image) return ERROR_INVALID_PARAMETER;
    HANDLE file = CreateFileW(image, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_DELETE,
                              NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) return GetLastError();
    DWORD n = GetFinalPathNameByHandleW(file, out_path, capacity, VOLUME_NAME_DOS | FILE_NAME_NORMALIZED);
    DWORD error = n ? ERROR_INSUFFICIENT_BUFFER : GetLastError();
    CloseHandle(file);
    if (!n || n >= capacity) {
        *out_path = 0;
        return error;
    }

    /* Use ordinary short names for MUI lookup. Leave extended long paths intact. */
    if (n < MAX_PATH && !wcsncmp(out_path, L"\\\\?\\", 4)) {
        if (!wcsncmp(out_path + 4, L"UNC\\", 4))
            wmemmove(out_path + 2, out_path + 8, n - 7);
        else if (n > 5 && out_path[5] == L':')
            wmemmove(out_path, out_path + 4, n - 3);
    }
    return ERROR_SUCCESS;
}
