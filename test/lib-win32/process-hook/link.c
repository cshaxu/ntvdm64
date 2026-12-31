#include "lib-win32/process-hook/staging_interface.h"
#include "lib-win32/process-hook/helper_interface.h"
#include "lib-win32/process-hook/startup_hooks_interface.h"
#include "../../support/process-hook/late_patch.h"
#include "helper_fixture_interface.h"
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#define LIB_WIN32_PROCESS_HOOK_TEST_CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static DWORD lib_win32_process_hook_test_unexpected(HANDLE child, const void *data, DWORD bytes, PCWSTR dll, void *unused)
{
    (void)child; (void)data; (void)bytes; (void)dll; (void)unused;
    exit(1);
}

static void lib_win32_process_hook_test_arguments(void)
{
    HINSTANCE instance = (HINSTANCE)(ULONG_PTR)2;
    lib_win32_process_hook_test_image = L"C:\\Windows\\System32\\rundll32.exe";
    lib_win32_process_hook_test_command = L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll\",#1 123 ab cd";
    PCWSTR arguments = lib_win32_process_hook_helper_arguments(instance);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(arguments && !wcscmp(arguments, L"123 ab cd"));
    const WCHAR *invalid[] = {
        L"rundll32.exe \"C:\\Fixtures\\nthook.dll\",#1 fixture",
        L"\"rundll32.exe\" C:\\Fixtures\\nthook.dll,#1 fixture",
        L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll",
        L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll\",#10 fixture"
    };
    for (unsigned i = 0; i < ARRAYSIZE(invalid); ++i) {
        lib_win32_process_hook_test_command = invalid[i];
        LIB_WIN32_PROCESS_HOOK_TEST_CHECK(!lib_win32_process_hook_helper_arguments(instance));
        LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_run_helper(
            lib_win32_process_hook_test_unexpected, NULL) == ERROR_INVALID_PARAMETER);
    }
}

int main(void)
{
    lib_win32_process_hook_test_arguments();
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_stage_process(NULL,NULL,NULL,0) == ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_stage_read(NULL,NULL,NULL) == ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_install_helper(NULL,NULL,NULL,0,NULL) == ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_run_helper(NULL,NULL) == ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(process_hook_late_patch_discard(NULL) == ERROR_INVALID_STATE);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_startup_commit() == ERROR_INVALID_STATE);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_startup_begin() == ERROR_SUCCESS);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_startup_begin() == ERROR_INVALID_STATE);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_startup_attach(NULL, NULL) == ERROR_INVALID_PARAMETER);
    lib_win32_process_hook_startup_abort();
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_startup_begin() == ERROR_SUCCESS);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_startup_commit() == ERROR_SUCCESS);
    lib_win32_process_hook_startup_abort();
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_startup_begin() == ERROR_INVALID_STATE);
    puts("PROCESS_HOOK_LINK_PASS");
    return 0;
}
