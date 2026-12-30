#include <ntpsapi_wow32.h>

/* Only the two boundary identities need OS threads. Back filler IDs with
 * the current thread, keeping the real PID, times, queries and close path.
 * Equal creation times also exercise first-slot tie breaking. */
static NTSTATUS NTAPI mvdm_host_wow32_test_open_thread(PHANDLE thread,
    ACCESS_MASK access, POBJECT_ATTRIBUTES attributes, CLIENT_ID *id)
{
    CLIENT_ID lookup = *id;
    if ((DWORD)lookup.UniqueThread >= 0xffffffe0u)
        lookup.UniqueThread = (HANDLE)GetCurrentThreadId();
    return NtOpenThread(thread, access, attributes, &lookup);
}

/* The resolver grows by 8 KiB per retry. Exercise the retry and the PID
 * walk without repeatedly enumerating every process on the workstation. */
static NTSTATUS NTAPI mvdm_host_wow32_test_processes(SYSTEM_INFORMATION_CLASS kind,
    PVOID buffer, ULONG bytes, PULONG required)
{
    PSYSTEM_PROCESS_INFORMATION entries = buffer;
    if (kind != SystemProcessInformation) return STATUS_INVALID_PARAMETER;
    *required = 40 * 1024;
    if (bytes < *required) return STATUS_INFO_LENGTH_MISMATCH;
    ZeroMemory(entries, 2 * sizeof(*entries));
    entries[0].NextEntryOffset = sizeof(*entries);
    entries[1].UniqueProcessId = (HANDLE)GetCurrentProcessId();
    RtlInitUnicodeString(&entries[1].ImageName, L"module-alias.exe");
    return STATUS_SUCCESS;
}

#define NtOpenThread mvdm_host_wow32_test_open_thread
#define NtQuerySystemInformation mvdm_host_wow32_test_processes
#include "wole2.c"
#undef NtQuerySystemInformation
#undef NtOpenThread
#undef CreateThread

PVOID FASTCALL malloc_w(ULONG size)
{
    return HeapAlloc(GetProcessHeap(), 0, size);
}

VOID FASTCALL free_w(PVOID value)
{
    if (value) HeapFree(GetProcessHeap(), 0, value);
}

static DWORD WINAPI mvdm_host_wow32_test_wait_for_gate(LPVOID value)
{
    WaitForSingleObject((HANDLE)value, INFINITE);
    return 0;
}

static int mvdm_host_wow32_test_exercise_alias_reuse_and_retirement(void)
{
    HANDLE gate, thread;
    DWORD tid, index;
    HTASK16 first = AddHtaskAlias(GetCurrentThreadId());
    int result = 1;
    if (!first) return 1;
    for (index = 0; index < 31; ++index) {
        HTASK16 slot = AddHtaskAlias(0xffffffe0u + index);
        if (!slot || slot == first || FindHtaskAlias(0xffffffe0u + index) != slot) return 1;
    }

    gate = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (!gate) return 1;
    thread = CreateThread(NULL, 0, mvdm_host_wow32_test_wait_for_gate, gate, 0, &tid);
    if (thread) {
        BOOL replaced = AddHtaskAlias(tid) == first && FindHtaskAlias(tid) == first &&
            !FindHtaskAlias(GetCurrentThreadId()) && GetHtaskAlias(first, NULL) == tid;
        /* Exit alone does not invalidate a pinned identity. */
        if (SetEvent(gate) && WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0 &&
            replaced && GetHtaskAlias(first, NULL) == tid) {
            RemoveHtaskAlias(first);
            if (!GetHtaskAlias(first, NULL)) result = 0;
        }
        CloseHandle(thread);
    }
    CloseHandle(gate);
    return result;
}

int __cdecl main(void)
{
    HTASK16 alias;
    CHAR full[32768];
    CHAR short_name[4] = { 'x', 'x', 'x', 'x' };
    CHAR one[1] = { 'x' };
    UINT full_length;
    UINT short_length;
    UINT one_length;
    DWORD written;
    static const CHAR marker[] = "WOW_MODULE_ALIAS_BOUNDS_AND_LIFETIME_OK\r\n";

    alias = AddHtaskAlias(GetCurrentThreadId());
    if (!alias || FindHtaskAlias(GetCurrentThreadId()) != alias) return 1;

    full_length = GetHtaskAliasProcessName(alias, full, sizeof(full));
    if (!full_length || full[full_length] != '\0') return 2;

    short_length = GetHtaskAliasProcessName(alias, short_name, sizeof(short_name));
    if (short_length != sizeof(short_name) - 1 || short_name[3] != '\0' ||
        memcmp(short_name, full, short_length) != 0) return 3;

    one_length = GetHtaskAliasProcessName(alias, one, sizeof(one));
    if (one_length || one[0] != '\0') return 4;
    RemoveHtaskAlias(alias);
    full[0] = 'x';
    if (GetHtaskAliasProcessName(0, full, sizeof(full)) != 0 ||
        full[0] != 'x') return 5;
    if (mvdm_host_wow32_test_exercise_alias_reuse_and_retirement()) return 7;

    UNREFERENCED_PARAMETER(full_length);
    UNREFERENCED_PARAMETER(short_length);
    UNREFERENCED_PARAMETER(one_length);
    if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), marker,
                   sizeof(marker) - 1, &written, NULL) ||
        written != sizeof(marker) - 1) return 6;
    return 0;
}
