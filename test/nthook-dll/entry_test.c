#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "nthook-dll/intercept.h"
#include "../lib-win32/process-hook/helper_fixture_interface.h"
#include "lib-win32/process-hook/helper_interface.h"

#define NTHOOK_DLL_TEST_CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); exit(1); } \
} while (0)

DWORD common_base_srv_broker_run16_id;
static DWORD nthook_dll_test_context_error, nthook_dll_test_context_mode;
static BOOL nthook_dll_test_context_found, nthook_dll_test_context_frontend;
static LONG nthook_dll_test_attach_result;
static unsigned nthook_dll_test_attaches, nthook_dll_test_context_reads, nthook_dll_test_disabled_threads;

static BOOL WINAPI nthook_dll_test_fixture_disable_threads(HMODULE instance)
{
    NTHOOK_DLL_TEST_CHECK(instance);
    ++nthook_dll_test_disabled_threads;
    return TRUE;
}

DWORD common_native_hook_context_read(common_native_hook_context *context, BOOL *found)
{
    ++nthook_dll_test_context_reads;
    context->run16_id = nthook_dll_test_context_frontend ? 0 : MAXDWORD;
    context->mode = nthook_dll_test_context_mode;
    context->frontend = nthook_dll_test_context_frontend ? (HANDLE)(ULONG_PTR)1 : NULL;
    *found = nthook_dll_test_context_found;
    return nthook_dll_test_context_error;
}

LONG nthook_dll_attach(void)
{
    ++nthook_dll_test_attaches;
    return nthook_dll_test_attach_result;
}

DWORD common_native_hook_helper_apply(HANDLE child, const void *packet, DWORD bytes, PCWSTR dll, void *unused)
{
    (void)child; (void)packet; (void)bytes; (void)dll; (void)unused;
    NTHOOK_DLL_TEST_CHECK(FALSE);
    return ERROR_NOT_SUPPORTED;
}

#define DisableThreadLibraryCalls nthook_dll_test_fixture_disable_threads
#include "../../src/nthook-dll/entry.c"

int main(void)
{
    HINSTANCE instance = (HINSTANCE)(ULONG_PTR)2;
    NTHOOK_DLL_TEST_CHECK(DllMain(instance, DLL_PROCESS_DETACH, NULL));
    NTHOOK_DLL_TEST_CHECK(!nthook_dll_test_context_reads && !nthook_dll_test_disabled_threads && !nthook_dll_test_attaches);

    nthook_dll_test_context_error = ERROR_INVALID_DATA;
    NTHOOK_DLL_TEST_CHECK(!DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    nthook_dll_test_context_error = ERROR_SUCCESS;
    nthook_dll_test_context_found = TRUE;
    nthook_dll_test_context_mode = MAXDWORD;
    NTHOOK_DLL_TEST_CHECK(!DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    NTHOOK_DLL_TEST_CHECK(!nthook_dll_test_attaches);
    nthook_dll_test_context_mode = COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT;
    nthook_dll_test_attach_result = ERROR_INVALID_FUNCTION;
    NTHOOK_DLL_TEST_CHECK(!DllMain(instance, DLL_PROCESS_ATTACH, NULL) && nthook_dll_test_attaches == 1);
    NTHOOK_DLL_TEST_CHECK(common_base_srv_broker_run16_id == MAXDWORD);
    nthook_dll_test_attach_result = NO_ERROR;
    nthook_dll_test_context_frontend = TRUE;
    NTHOOK_DLL_TEST_CHECK(DllMain(instance, DLL_PROCESS_ATTACH, NULL) && nthook_dll_test_attaches == 2);
    NTHOOK_DLL_TEST_CHECK(!common_base_srv_broker_run16_id);
    NTHOOK_DLL_TEST_CHECK(nthook_dll_process_context.mode == COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT && nthook_dll_process_context.frontend);

    nthook_dll_test_context_found = FALSE;
    lib_win32_process_hook_test_image = L"C:\\Windows\\System32\\rundll32.exe";
    lib_win32_process_hook_test_command = L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll\",#1 fixture";
    NTHOOK_DLL_TEST_CHECK(DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    lib_win32_process_hook_test_image = L"C:\\Windows\\SysWOW64\\RUNDLL32.EXE";
    NTHOOK_DLL_TEST_CHECK(DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    lib_win32_process_hook_test_command = L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll\",#2 fixture";
    NTHOOK_DLL_TEST_CHECK(!DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    lib_win32_process_hook_test_command = L"\"rundll32.exe\" \"C:\\Fixtures\\other.dll\",#1 fixture";
    NTHOOK_DLL_TEST_CHECK(!DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    lib_win32_process_hook_test_command = L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll\",#1 fixture";
    lib_win32_process_hook_test_image = L"C:\\Fixtures\\rundll32.exe";
    NTHOOK_DLL_TEST_CHECK(!DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    lib_win32_process_hook_test_image = L"C:\\Windows\\System32\\rundll32.exe";
    lib_win32_process_hook_test_command = L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll\",#1 123 ab cd";
    NTHOOK_DLL_TEST_CHECK(!wcscmp(lib_win32_process_hook_helper_arguments(instance), L"123 ab cd"));
    const WCHAR *invalid[] = {
        L"rundll32.exe \"C:\\Fixtures\\nthook.dll\",#1 fixture",
        L"\"rundll32.exe\" C:\\Fixtures\\nthook.dll,#1 fixture",
        L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll",
        L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll\",#10 fixture"
    };
    for (unsigned i = 0; i < ARRAYSIZE(invalid); ++i) {
        lib_win32_process_hook_test_command = invalid[i];
        NTHOOK_DLL_TEST_CHECK(!lib_win32_process_hook_helper_arguments(instance));
        NTHOOK_DLL_TEST_CHECK(lib_win32_process_hook_run_helper(common_native_hook_helper_apply,NULL)==ERROR_INVALID_PARAMETER);
    }
    NTHOOK_DLL_TEST_CHECK(nthook_dll_test_context_reads == 9 && nthook_dll_test_disabled_threads == 9 && nthook_dll_test_attaches == 2);
    puts("PASS NTHOOK entry decisions and passive helper admission");
    return 0;
}
