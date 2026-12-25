#include "compat/include/host_context.h"
#include "../../../src/compat/worker/mvdm_softpc_firmware_interface.h"

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

int main(int argc, char **argv)
{
    compat_host_context context = {0};
    char media_root[MAX_PATH];
    char path[COMPAT_WORKER_SYSTEM_ROOT_BYTES + 32u];
    char system_path[COMPAT_WORKER_SYSTEM_ROOT_BYTES + 32u];
    char small_path[4];
    char executable_root[MAX_PATH];
    char profile_path[MAX_PATH];
    wchar_t expected_path[COMPAT_WORKER_SYSTEM_ROOT_BYTES + 32u];
    wchar_t wide_path[COMPAT_WORKER_SYSTEM_ROOT_BYTES + 32u];

    if (argc != 2 && argc != 3) return 10;
    if (!GetFullPathNameA(argv[1], sizeof(media_root), media_root, NULL)) return 18;
    argv[1] = media_root;
    context.state = COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
    context.epoch = 1u;
    if (strcpy_s(context.mvdm_system_root, sizeof(context.mvdm_system_root), media_root) != 0 ||
        !COMPAT_WORKER_HOST_CONTEXT_BIND(&context)) return 1;
    if (argc == 3) {
        if (strcmp(argv[2], "--flat-copy-only") != 0 ||
            _snprintf_s(system_path, sizeof(system_path), _TRUNCATE,
                "%s\\NTIO.SYS", argv[1]) < 0 ||
            GetFileAttributesA(system_path) == INVALID_FILE_ATTRIBUTES)
            return 14;
        if (mvdm_softpc_system_find_file("NTIO.SYS", path, sizeof(path)) ||
            path[0] != '\0') return 15;
        if (!COMPAT_WORKER_HOST_CONTEXT_UNBIND(&context)) return 16;
        compat_worker_host_context_dispose(&context);
        return 0;
    }
    if (!mvdm_softpc_system_copy_root(path, (uint32_t)sizeof(path)) ||
        strcmp(path, argv[1]) != 0) return 5;
    if (mvdm_softpc_system_copy_root(small_path, (uint32_t)sizeof(small_path)) ||
        small_path[0] != '\0') return 6;
    if (compat_guest_fs_system_root_a(executable_root, sizeof(executable_root))) return 17;
    if (NtvdmGetWindowsDirectoryA(path, (uint32_t)sizeof(path)) !=
            strlen(executable_root) || strcmp(path, executable_root) != 0) return 7;
    if (NtvdmGetWindowsDirectoryA(small_path, (uint32_t)sizeof(small_path)) !=
            strlen(executable_root) + 1u) return 8;
    if (!NtvdmGetSystemDirectoryA(system_path,
            (uint32_t)sizeof(system_path)) ||
        strstr(system_path, "system32") == NULL) return 9;
    if (!MultiByteToWideChar(CP_ACP, 0, executable_root, -1, expected_path,
            sizeof(expected_path) / sizeof(expected_path[0]))) return 10;
    if (!NtvdmGetWindowsDirectoryW(wide_path,
            (uint32_t)(sizeof(wide_path) / sizeof(wide_path[0]))) ||
        wcscmp(wide_path, expected_path) != 0) return 11;
    if (!NtvdmGetSystemDirectoryW(wide_path,
            (uint32_t)(sizeof(wide_path) / sizeof(wide_path[0]))) ||
        wcsstr(wide_path, L"system32") == NULL) return 12;
    if (!mvdm_softpc_system_find_file("NTIO.SYS", path,
            (uint32_t)sizeof(path)) ||
        _snprintf_s(system_path, sizeof(system_path), _TRUNCATE,
            "%s\\system32\\NTIO.SYS", argv[1]) < 0 ||
        _stricmp(path, system_path) != 0)
        return 2;
    if (!mvdm_softpc_system_find_file("system.ini", path,
            (uint32_t)sizeof(path)) ||
        _snprintf_s(system_path, sizeof(system_path), _TRUNCATE,
            "%s\\system.ini", argv[1]) < 0 ||
        _stricmp(path, system_path) != 0) return 13;
    if (mvdm_softpc_system_find_file("missing.sys", path,
            (uint32_t)sizeof(path)) || path[0] != '\0') return 3;
    if (!mvdm_softpc_profile_shadow_system_ini(profile_path, sizeof(profile_path)) ||
        !_stricmp(profile_path, system_path) ||
        GetFileAttributesA(profile_path) == INVALID_FILE_ATTRIBUTES ||
        !mvdm_softpc_profile_shadow_system_ini(path, sizeof(path)) ||
        strcmp(profile_path, path) != 0) return 19;
    if (mvdm_softpc_profile_shadow_system_ini(small_path, sizeof(small_path)) ||
        small_path[0] != '\0') return 20;
    if (!COMPAT_WORKER_HOST_CONTEXT_UNBIND(&context)) return 4;
    if (mvdm_softpc_profile_shadow_system_ini(path, sizeof(path)) || path[0] != '\0')
        return 21;
    compat_worker_host_context_dispose(&context);
    if (GetFileAttributesA(profile_path) != INVALID_FILE_ATTRIBUTES ||
        GetLastError() != ERROR_FILE_NOT_FOUND) return 22;
    puts("PASS media roots and SYSTEM.INI shadow reuse, refusal and cleanup");
    return 0;
}
