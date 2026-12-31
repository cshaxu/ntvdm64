#include "compat/base/process_path_interface.h"
#include "lib-win32/process-image/resource_id_interface.h"
#include <stdio.h>
#include <wchar.h>

typedef struct {
    PCSTR input, leaf, calls;
    DWORD path_error, version_error;
} compat_guest_fs_test_case;
static const compat_guest_fs_test_case *compat_guest_fs_test_load;
static PCSTR compat_guest_fs_test_next;

static void compat_guest_fs_test_record(char step)
{
    if (*compat_guest_fs_test_next != step) {
        fprintf(stderr, "Unexpected %c for %s\n", step, compat_guest_fs_test_load->input);
        compat_guest_fs_test_next = "!";
        return;
    }
    ++compat_guest_fs_test_next;
}

static DWORD compat_guest_fs_test_path(PCSTR leaf, WCHAR path[MAX_PATH])
{
    if (strcmp(leaf, compat_guest_fs_test_load->leaf)) return ERROR_BAD_ARGUMENTS;
    compat_guest_fs_test_record('P');
    wcscpy_s(path, MAX_PATH, L"resolved");
    return compat_guest_fs_test_load->path_error;
}

static DWORD compat_guest_fs_test_version(PCWSTR path)
{
    if (wcscmp(path, L"resolved")) return ERROR_BAD_ARGUMENTS;
    compat_guest_fs_test_record('V');
    return compat_guest_fs_test_load->version_error;
}

static HMODULE compat_guest_fs_test_wide(PCWSTR path)
{
    compat_guest_fs_test_record('W');
    return wcscmp(path, L"resolved") ? NULL : (HMODULE)1;
}

static HMODULE compat_guest_fs_test_ansi(PCSTR path)
{
    compat_guest_fs_test_record('A');
    return strcmp(path, compat_guest_fs_test_load->leaf) ? NULL : (HMODULE)1;
}

#define compat_base_image_path compat_guest_fs_test_path
#define lib_win32_process_image_match_version compat_guest_fs_test_version
#define LoadLibraryW compat_guest_fs_test_wide
#define LoadLibraryA compat_guest_fs_test_ansi
#include "compat/guest-fs/package_load.c"

int main(void)
{
    static const compat_guest_fs_test_case cases[] = {
        {"C:\\old\\wow32", "WOW32.DLL", "PVW", 0, 0},
        {"f:vdmredir.DlL", "VDMREDIR.DLL", "PVW", 0, 0},
        {"other/vcdex.dll", "VCDEX.DLL", "PVW", 0, 0},
        {"VJOY.DLL", "VJOY.DLL", "PVW", 0, 0},
        {"NTVDMD", "NTVDMD.DLL", "PVW", 0, 0},
        {"wow32.dll", "WOW32.DLL", "P", ERROR_PATH_NOT_FOUND, 0},
        {"wow32.dll", "WOW32.DLL", "PV", 0, ERROR_REVISION_MISMATCH},
        {"C:\\old\\WOW32X.DLL", "C:\\old\\WOW32X.DLL", "A", 0, 0},
        {"wow32.dll.bak", "wow32.dll.bak", "A", 0, 0}
    };
    for (unsigned i = 0; i < ARRAYSIZE(cases); ++i) {
        compat_guest_fs_test_load = &cases[i];
        compat_guest_fs_test_next = cases[i].calls;
        DWORD error = cases[i].path_error | cases[i].version_error;
        HMODULE module = compat_guest_fs_package_load(cases[i].input);
        if ((error ? module != NULL || GetLastError() != error : module != (HMODULE)1) ||
            *compat_guest_fs_test_next) {
            fprintf(stderr, "FAIL %s pending %s\n", cases[i].input, compat_guest_fs_test_next);
            return 1;
        }
    }
    return 0;
}
