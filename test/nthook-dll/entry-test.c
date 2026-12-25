#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "nthook-dll/intercept.h"
#include "../lib-win32/process-hook/helper_fixture_interface.h"
#include "lib-win32/process-hook/helper_interface.h"

#define CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); exit(1); } \
} while (0)

DWORD common_base_srv_broker_run16_id;
static DWORD context_error, context_mode;
static BOOL context_found, context_frontend;
static LONG attach_result;
static unsigned attaches, context_reads, disabled_threads;

static BOOL WINAPI fixture_disable_threads(HMODULE instance)
{
    CHECK(instance);
    ++disabled_threads;
    return TRUE;
}

DWORD common_native_hook_context_read(common_native_hook_context *context, BOOL *found)
{
    ++context_reads;
    context->run16_id = context_frontend ? 0 : MAXDWORD;
    context->mode = context_mode;
    context->frontend = context_frontend ? (HANDLE)(ULONG_PTR)1 : NULL;
    *found = context_found;
    return context_error;
}

LONG nthook_attach(void)
{
    ++attaches;
    return attach_result;
}

DWORD common_native_hook_helper_apply(HANDLE child, const void *packet, DWORD bytes, PCWSTR dll, void *unused)
{
    (void)child; (void)packet; (void)bytes; (void)dll; (void)unused;
    CHECK(FALSE);
    return ERROR_NOT_SUPPORTED;
}

#define DisableThreadLibraryCalls fixture_disable_threads
#include "../../src/nthook-dll/entry.c"

int main(void)
{
    HINSTANCE instance = (HINSTANCE)(ULONG_PTR)2;
    CHECK(DllMain(instance, DLL_PROCESS_DETACH, NULL));
    CHECK(!context_reads && !disabled_threads && !attaches);

    context_error = ERROR_INVALID_DATA;
    CHECK(!DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    context_error = ERROR_SUCCESS;
    context_found = TRUE;
    context_mode = MAXDWORD;
    CHECK(!DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    CHECK(!attaches);
    context_mode = COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT;
    attach_result = ERROR_INVALID_FUNCTION;
    CHECK(!DllMain(instance, DLL_PROCESS_ATTACH, NULL) && attaches == 1);
    CHECK(common_base_srv_broker_run16_id == MAXDWORD);
    attach_result = NO_ERROR;
    context_frontend = TRUE;
    CHECK(DllMain(instance, DLL_PROCESS_ATTACH, NULL) && attaches == 2);
    CHECK(!common_base_srv_broker_run16_id);
    CHECK(nthook_process_context.mode == COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT && nthook_process_context.frontend);

    context_found = FALSE;
    lib_win32_process_hook_test_image = L"C:\\Windows\\System32\\rundll32.exe";
    lib_win32_process_hook_test_command = L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll\",#1 fixture";
    CHECK(DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    lib_win32_process_hook_test_image = L"C:\\Windows\\SysWOW64\\RUNDLL32.EXE";
    CHECK(DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    lib_win32_process_hook_test_command = L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll\",#2 fixture";
    CHECK(!DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    lib_win32_process_hook_test_command = L"\"rundll32.exe\" \"C:\\Fixtures\\other.dll\",#1 fixture";
    CHECK(!DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    lib_win32_process_hook_test_command = L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll\",#1 fixture";
    lib_win32_process_hook_test_image = L"C:\\Fixtures\\rundll32.exe";
    CHECK(!DllMain(instance, DLL_PROCESS_ATTACH, NULL));
    lib_win32_process_hook_test_image = L"C:\\Windows\\System32\\rundll32.exe";
    lib_win32_process_hook_test_command = L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll\",#1 123 ab cd";
    CHECK(!wcscmp(lib_win32_process_hook_helper_arguments(instance), L"123 ab cd"));
    const WCHAR *invalid[] = {
        L"rundll32.exe \"C:\\Fixtures\\nthook.dll\",#1 fixture",
        L"\"rundll32.exe\" C:\\Fixtures\\nthook.dll,#1 fixture",
        L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll",
        L"\"rundll32.exe\" \"C:\\Fixtures\\nthook.dll\",#10 fixture"
    };
    for (unsigned i = 0; i < ARRAYSIZE(invalid); ++i) {
        lib_win32_process_hook_test_command = invalid[i];
        CHECK(!lib_win32_process_hook_helper_arguments(instance));
        CHECK(lib_win32_process_hook_run_helper(common_native_hook_helper_apply,NULL)==ERROR_INVALID_PARAMETER);
    }
    CHECK(context_reads == 9 && disabled_threads == 9 && attaches == 2);
    puts("PASS NTHOOK entry decisions and passive helper admission");
    return 0;
}
