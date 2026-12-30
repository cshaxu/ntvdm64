/* Restricted process access for read-only test snapshots. */
#ifndef NTVDM_TEST_OWNED_WORKER_H
#define NTVDM_TEST_OWNED_WORKER_H
#include <windows.h>
#include "observer-temp.h"
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

static BOOL test_worker_path(const wchar_t *file)
{
    return observer_stage_receipt(file, L"\\system32\\ntvdm.exe");
}

static BOOL test_worker_module(HANDLE process, DWORD pid, const wchar_t *file,
    uint64_t expected_creation, MODULEENTRY32W *module)
{
    wchar_t actual[MAX_PATH];
    DWORD size = _countof(actual);
    HANDLE snapshot;
    BOOL valid;
    if (GetProcessId(process) != pid ||
        !QueryFullProcessImageNameW(process, 0, actual, &size) || _wcsicmp(actual, file)) return FALSE;
    if (expected_creation) {
        FILETIME created, exit, kernel, user;
        if (!GetProcessTimes(process, &created, &exit, &kernel, &user) ||
            ((uint64_t)created.dwHighDateTime << 32 | created.dwLowDateTime) != expected_creation) return FALSE;
    }
    snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snapshot == INVALID_HANDLE_VALUE) return FALSE;
    module->dwSize = sizeof(*module);
    valid = Module32FirstW(snapshot, module) && !_wcsicmp(module->szExePath, file) &&
        module->th32ProcessID == pid && (uintptr_t)module->modBaseAddr <= UINT32_MAX;
    CloseHandle(snapshot);
    return valid;
}

static BOOL test_read_process(HANDLE process, uintptr_t address, void *buffer, size_t size)
{
    SIZE_T got = 0;
    return address && ReadProcessMemory(process, (const void *)address, buffer, size, &got) && got == size;
}
#endif
