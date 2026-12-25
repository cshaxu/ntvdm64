#include "helper_fixture_interface.h"
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

PCWSTR lib_win32_process_hook_test_image, lib_win32_process_hook_test_command;
static const WCHAR lib_win32_process_hook_test_fixture_module[] = L"C:\\Fixtures\\nthook.dll";

static DWORD lib_win32_process_hook_test_fixture_copy(WCHAR *output, DWORD capacity, PCWSTR value)
{
    size_t length = wcslen(value);
    if (length >= capacity) {
        fprintf(stderr, "line %d: length < capacity\n", __LINE__);
        exit(1);
    }
    memcpy(output, value, (length + 1) * sizeof(WCHAR));
    return (DWORD)length;
}

static DWORD WINAPI lib_win32_process_hook_test_fixture_module_name(HMODULE instance, WCHAR *output, DWORD capacity)
{
    return lib_win32_process_hook_test_fixture_copy(output, capacity, instance ? lib_win32_process_hook_test_fixture_module : lib_win32_process_hook_test_image);
}

static UINT WINAPI lib_win32_process_hook_test_fixture_system_directory(WCHAR *output, UINT capacity)
{
    return lib_win32_process_hook_test_fixture_copy(output, capacity, L"C:\\Windows\\System32");
}

static UINT WINAPI lib_win32_process_hook_test_fixture_wow_directory(WCHAR *output, UINT capacity)
{
    return lib_win32_process_hook_test_fixture_copy(output, capacity, L"C:\\Windows\\SysWOW64");
}

static WCHAR *WINAPI lib_win32_process_hook_test_fixture_command_line(void)
{
    return (WCHAR *)lib_win32_process_hook_test_command;
}

#define GetModuleFileNameW lib_win32_process_hook_test_fixture_module_name
#define GetSystemDirectoryW lib_win32_process_hook_test_fixture_system_directory
#define GetSystemWow64DirectoryW lib_win32_process_hook_test_fixture_wow_directory
#define GetCommandLineW lib_win32_process_hook_test_fixture_command_line
#include "lib-win32/process-hook/helper.c"
