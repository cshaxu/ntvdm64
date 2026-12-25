#include "common/native-hook/context.h"
#include "lib-win32/process-hook/payload_interface.h"
#include "lib-win32/process-hook/staging_interface.h"
#include <wchar.h>
static DWORD staged(const void *data, DWORD bytes, DWORD machine, void *out)
{
    return nthook_context_parse(out, data, bytes, machine);
}
static DWORD direct(const void *data, DWORD bytes, void *out)
{
    return staged(data, bytes, NTHOOK_MACHINE, out);
}
DWORD nthook_context_read(nthook_context *out, BOOL *found)
{
    if (!out || !found) return ERROR_INVALID_PARAMETER;
    ZeroMemory(out, sizeof(*out));
    DWORD error = lib_win32_process_hook_stage_read(staged, out, found);
    if (error) return error;
    if (*found) return lib_win32_process_hook_stage_restore();
    return lib_win32_process_hook_payload_take(direct, out, found);
}
DWORD nthook_context_paths(nthook_context *out)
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
