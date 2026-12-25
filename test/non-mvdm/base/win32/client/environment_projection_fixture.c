#include <windows.h>
#include <nt.h>
#include <ntrtl.h>

BOOL BaseCreateVDMEnvironment(PWCHAR environment, ANSI_STRING *ansi,
    UNICODE_STRING *unicode);
BOOL BaseDestroyVDMEnvironment(ANSI_STRING *ansi, UNICODE_STRING *unicode);

/* RTL lengths are bytes. A short buffer includes the missing terminator
 * in its required size, while successful results exclude it. */
static int non_mvdm_client_test_native_directory_contract(void)
{
    WCHAR saved[MAX_PATH], directory[MAX_PATH], path[MAX_PATH], expected[MAX_PATH];
    WCHAR relative[] = L"?:rtl-path.tmp";
    PWSTR part = NULL, expectedPart;
    UNICODE_STRING target, original;
    DWORD n = GetCurrentDirectoryW(ARRAYSIZE(saved), saved);
    int result = 0;
    if (!n || n >= ARRAYSIZE(saved)) return 12;
    RtlInitUnicodeString(&original, saved);
    n = GetWindowsDirectoryW(directory, ARRAYSIZE(directory));
    if (!n || n >= ARRAYSIZE(directory) || directory[1] != L':') return 13;
    RtlInitUnicodeString(&target, directory);
    if (!NT_SUCCESS(RtlSetCurrentDirectory_U(&target))) return 14;
    if (RtlGetCurrentDirectory_U(sizeof(path), path) != target.Length ||
        memcmp(path, directory, target.MaximumLength)) result = 15;
    relative[0] = directory[0];
    n = GetFullPathNameW(relative, ARRAYSIZE(expected), expected, &expectedPart);
    if (!n || n >= ARRAYSIZE(expected) || !expectedPart ||
        RtlGetFullPathName_U(relative, sizeof(WCHAR), path, NULL) != (n + 1) * sizeof(WCHAR) ||
        RtlGetFullPathName_U(relative, sizeof(path), path, &part) != n * sizeof(WCHAR) ||
        part != path + (expectedPart - expected) ||
        memcmp(path, expected, (n + 1) * sizeof(WCHAR))) result = 16;
    if (!NT_SUCCESS(RtlSetCurrentDirectory_U(&original))) return 17;
    return result;
}

int main(void)
{
    LPWCH current;
    ANSI_STRING explicitAnsi;
    ANSI_STRING clonedAnsi;
    UNICODE_STRING explicitUnicode;
    UNICODE_STRING clonedUnicode;
    BOOL ok;
    MEMORY_BASIC_INFORMATION memory;
    PVOID explicitAllocation, clonedAllocation;

    ZeroMemory(&explicitAnsi, sizeof(explicitAnsi));
    ZeroMemory(&clonedAnsi, sizeof(clonedAnsi));
    ZeroMemory(&explicitUnicode, sizeof(explicitUnicode));
    ZeroMemory(&clonedUnicode, sizeof(clonedUnicode));
    current = GetEnvironmentStringsW();
    if (current == NULL) return 2;
    ok = BaseCreateVDMEnvironment(current, &explicitAnsi, &explicitUnicode);
    FreeEnvironmentStringsW(current);
    if (!ok) return 3;
    ok = BaseCreateVDMEnvironment(NULL, &clonedAnsi, &clonedUnicode);
    if (!ok) return 5;
    ok = explicitUnicode.Length >= 2 * sizeof(WCHAR) &&
        explicitUnicode.Length == clonedUnicode.Length &&
        explicitUnicode.Buffer[explicitUnicode.Length / sizeof(WCHAR) - 2] == 0 &&
        explicitUnicode.Buffer[explicitUnicode.Length / sizeof(WCHAR) - 1] == 0 &&
        memcmp(explicitUnicode.Buffer, clonedUnicode.Buffer,
            explicitUnicode.Length) == 0 &&
        explicitAnsi.Length >= 2 && explicitAnsi.Length == clonedAnsi.Length &&
        explicitAnsi.Buffer[explicitAnsi.Length - 2] == 0 &&
        explicitAnsi.Buffer[explicitAnsi.Length - 1] == 0 &&
        memcmp(explicitAnsi.Buffer, clonedAnsi.Buffer, explicitAnsi.Length) == 0;
    explicitAllocation = explicitUnicode.Buffer;
    clonedAllocation = clonedUnicode.Buffer;
    if (!VirtualQuery(explicitAllocation, &memory, sizeof(memory)) ||
        memory.Type != MEM_PRIVATE || memory.AllocationBase != explicitAllocation) return 8;
    (void)BaseDestroyVDMEnvironment(&explicitAnsi, &explicitUnicode);
    (void)BaseDestroyVDMEnvironment(&clonedAnsi, &clonedUnicode);
    if (!VirtualQuery(explicitAllocation, &memory, sizeof(memory)) ||
        memory.State != MEM_FREE) return 9;
    if (!VirtualQuery(clonedAllocation, &memory, sizeof(memory)) ||
        memory.State != MEM_FREE) return 10;
    SetLastError(ERROR_SUCCESS);
    if (BaseCreateVDMEnvironment(NULL, NULL, &explicitUnicode) ||
        GetLastError() != ERROR_INVALID_PARAMETER) return 11;
    return ok ? non_mvdm_client_test_native_directory_contract() : 6;
}
