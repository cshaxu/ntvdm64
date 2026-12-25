#include "common/native-hook/context_interface.h"
#include "lib-win32/process-hook/payload_interface.h"
#include "lib-win32/process-hook/staging_interface.h"
#include <wchar.h>
static DWORD common_native_hook_staged(const void *data, DWORD bytes, DWORD machine, void *out)
{
    return common_native_hook_context_parse(out, data, bytes, machine);
}
static DWORD common_native_hook_direct(const void *data, DWORD bytes, void *out)
{
    return common_native_hook_staged(data, bytes, COMMON_NATIVE_HOOK_MACHINE, out);
}
DWORD common_native_hook_context_read(common_native_hook_context *out, BOOL *found)
{
    if (!out || !found) return ERROR_INVALID_PARAMETER;
    ZeroMemory(out, sizeof(*out));
    DWORD error = lib_win32_process_hook_stage_read(common_native_hook_staged, out, found);
    if (error) return error;
    if (*found) return lib_win32_process_hook_stage_restore();
    return lib_win32_process_hook_payload_take(common_native_hook_direct, out, found);
}
DWORD common_native_hook_context_paths(common_native_hook_context *out)
{
    WCHAR image[MAX_PATH];
    DWORD count = GetModuleFileNameW(NULL, image, MAX_PATH);
    if (!count) return GetLastError();
    if (count >= MAX_PATH) return ERROR_FILENAME_EXCED_RANGE;
    PWSTR leaf = wcsrchr(image, L'\\');
    if (!leaf) return ERROR_BAD_PATHNAME;
    ZeroMemory(out, sizeof(*out));
    PCWSTR names[] = {L"run16.exe", L"nthook32.dll", L"nthook64.dll"};
    PWSTR fields[] = {out->launcher, out->hook, out->hook64};
    for (int i = 0; i < 3; ++i) {
        if (wcslen(names[i]) >= MAX_PATH - (size_t)(leaf + 1 - image)) return ERROR_FILENAME_EXCED_RANGE;
        wcscpy_s(leaf + 1, MAX_PATH - (size_t)(leaf + 1 - image), names[i]);
        wcscpy_s(fields[i], MAX_PATH, image);
    }
    return 0;
}
