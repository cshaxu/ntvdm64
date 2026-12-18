#include <windows.h>
#include <nt.h>
#include <ntrtl.h>

BOOL BaseCreateVDMEnvironment(PWCHAR environment, ANSI_STRING *ansi,
    UNICODE_STRING *unicode);
BOOL BaseDestroyVDMEnvironment(ANSI_STRING *ansi, UNICODE_STRING *unicode);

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
    return ok ? 0 : 6;
}
