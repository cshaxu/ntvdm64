#include "duplicate.h"

win32_handle_compare_fn win32_handle_compare_provider(void)
{
    HMODULE base = GetModuleHandleW(L"kernelbase.dll");
    return (win32_handle_compare_fn)GetProcAddress(base, "CompareObjectHandles");
}

DWORD win32_handle_duplicate(HANDLE from, HANDLE source, HANDLE to, HANDLE *output)
{
    if (!output) return ERROR_INVALID_PARAMETER;
    if (DuplicateHandle(from, source, to, output, 0, FALSE, DUPLICATE_SAME_ACCESS))
        return ERROR_SUCCESS;
    *output = NULL;
    return GetLastError();
}

void win32_handle_close_remote(HANDLE owner, HANDLE remote)
{
    if (remote) DuplicateHandle(owner, remote, NULL, NULL, 0, FALSE, DUPLICATE_CLOSE_SOURCE);
}
