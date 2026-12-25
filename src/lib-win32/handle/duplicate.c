#include "duplicate_interface.h"

lib_win32_handle_compare_fn lib_win32_handle_compare_provider(void)
{
    HMODULE base = GetModuleHandleW(L"kernelbase.dll");
    return (lib_win32_handle_compare_fn)GetProcAddress(base, "CompareObjectHandles");
}

DWORD lib_win32_handle_duplicate(HANDLE from, HANDLE source, HANDLE to, HANDLE *out_handle)
{
    if (!out_handle) return ERROR_INVALID_PARAMETER;
    if (DuplicateHandle(from, source, to, out_handle, 0, FALSE, DUPLICATE_SAME_ACCESS))
        return ERROR_SUCCESS;
    *out_handle = NULL;
    return GetLastError();
}

void lib_win32_handle_close_remote(HANDLE owner, HANDLE remote)
{
    if (remote) DuplicateHandle(owner, remote, NULL, NULL, 0, FALSE, DUPLICATE_CLOSE_SOURCE);
}
