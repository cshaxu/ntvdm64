#define WIN32_NO_STATUS
#include <windows.h>
#include <winternl.h>
#undef WIN32_NO_STATUS
#include <ntstatus.h>
#include <stdio.h>
#include <string.h>
#include "compat/include/opennt_support_thread.h"
BOOL OpenNtRtlRefreshEnvironmentSnapshot(VOID);
NTSTATUS NTAPI RtlUnicodeStringToCountedOemString(PANSI_STRING, PCUNICODE_STRING, BOOLEAN);
NTSTATUS NTAPI RtlUnicodeStringToOemString(PANSI_STRING, PCUNICODE_STRING, BOOLEAN);
BOOLEAN NTAPI RtlEqualUnicodeString(PCUNICODE_STRING, PCUNICODE_STRING, BOOLEAN);
#define REQUIRE(x) do { if (!(x)) { printf("FAIL line %d\n", __LINE__); return 1; } } while (0)

typedef struct environment_case {
    PVOID final_snapshot;
    BOOL explicit_exit;
    BOOL replace_from_rtl;
} environment_case;

static DWORD WINAPI environment_thread(PVOID argument)
{
    environment_case *test = argument;
    SetLastError(0xe0447015);
    POPENNT_SUPPORT_TEB teb = opennt_support_current_teb();
    DWORD first = GetLastError();
    SetLastError(0xe0447016);
    if (teb != opennt_support_current_teb() || GetLastError() != 0xe0447016) return 16;
    if (first != 0xe0447015) { printf("cold=%08lx\n",first); return 15; }
    POPENNT_SUPPORT_PROCESS_PARAMETERS parameters = NtCurrentPeb()->ProcessParameters;
    PVOID previous = parameters->Environment;
    MEMORY_BASIC_INFORMATION memory;
    if (!previous || !OpenNtRtlRefreshEnvironmentSnapshot()) return 11;
    if (parameters->Environment == previous) return 12;
    if (!VirtualQuery(previous, &memory, sizeof(memory)) || memory.State != MEM_FREE)
        return 13;
    if (test->replace_from_rtl) {
        PVOID replacement = VirtualAlloc(NULL, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (!replacement) return 14;
        previous = parameters->Environment;
        parameters->Environment = replacement;
        VirtualFree(previous, 0, MEM_RELEASE);
    }
    test->final_snapshot = parameters->Environment;
    if (test->explicit_exit) ExitThread(0);
    return 0;
}

static int environment_lifetime(void)
{
    unsigned i;
    PVOID main_snapshot = NtCurrentPeb()->ProcessParameters->Environment;
    WCHAR *oversized;
    REQUIRE(main_snapshot != NULL);
    oversized = HeapAlloc(GetProcessHeap(), 0, 32767 * sizeof(WCHAR));
    REQUIRE(oversized != NULL);
    for (i = 0; i != 32766; ++i) oversized[i] = L'x';
    oversized[32766] = 0;
    REQUIRE(SetEnvironmentVariableW(L"NTVDM_ENVIRONMENT_LIFETIME_FIXTURE", oversized));
    HeapFree(GetProcessHeap(), 0, oversized);
    REQUIRE(!OpenNtRtlRefreshEnvironmentSnapshot());
    REQUIRE(SetEnvironmentVariableW(L"NTVDM_ENVIRONMENT_LIFETIME_FIXTURE", NULL));
    REQUIRE(NtCurrentPeb()->ProcessParameters->Environment == main_snapshot);
    for (i = 0; i != 32; ++i) {
        environment_case test = { NULL, (i & 1) != 0, (i & 2) != 0 };
        HANDLE thread = CreateThread(NULL, 0, environment_thread, &test, 0, NULL);
        DWORD result;
        MEMORY_BASIC_INFORMATION memory;
        REQUIRE(thread != NULL);
        REQUIRE(WaitForSingleObject(thread, 10000) == WAIT_OBJECT_0);
        REQUIRE(GetExitCodeThread(thread, &result));
        CloseHandle(thread);
        REQUIRE(result == 0 && test.final_snapshot != NULL);
        REQUIRE(VirtualQuery(test.final_snapshot, &memory, sizeof(memory)) != 0);
        REQUIRE(memory.State == MEM_FREE);
        REQUIRE(NtCurrentPeb()->ProcessParameters->Environment == main_snapshot);
        REQUIRE(VirtualQuery(main_snapshot, &memory, sizeof(memory)) != 0);
        REQUIRE(memory.State == MEM_COMMIT);
    }
    puts("environment lifetime: 32 thread exits, refresh and replacement passed");
    return 0;
}

/* XP x86 stringsp.asm distinguishes NULL from a non-NULL empty string. */
static int string_initialization(void)
{
    ANSI_STRING ansi;
    UNICODE_STRING unicode, empty, text;
    unsigned mode;
    char narrow_empty[] = "", narrow_text[] = "ab";
    WCHAR wide_empty[] = L"", wide_text[] = L"ab";
    RtlInitAnsiString(&ansi, NULL);
    REQUIRE(!ansi.Buffer && !ansi.Length && !ansi.MaximumLength);
    RtlInitAnsiString(&ansi, narrow_empty);
    REQUIRE(ansi.Buffer == narrow_empty && !ansi.Length && ansi.MaximumLength == 1);
    RtlInitAnsiString(&ansi, narrow_text);
    REQUIRE(ansi.Buffer == narrow_text && ansi.Length == 2 && ansi.MaximumLength == 3);
    RtlInitString(&ansi, NULL);
    REQUIRE(!ansi.Buffer && !ansi.Length && !ansi.MaximumLength);
    RtlInitString(&ansi, narrow_empty);
    REQUIRE(ansi.Buffer == narrow_empty && !ansi.Length && ansi.MaximumLength == 1);
    RtlInitString(&ansi, narrow_text);
    REQUIRE(ansi.Buffer == narrow_text && ansi.Length == 2 && ansi.MaximumLength == 3);
    RtlInitUnicodeString(&unicode, NULL);
    REQUIRE(!unicode.Buffer && !unicode.Length && !unicode.MaximumLength);
    RtlInitUnicodeString(&empty, wide_empty);
    REQUIRE(empty.Buffer == wide_empty && !empty.Length && empty.MaximumLength == sizeof(WCHAR));
    RtlInitUnicodeString(&text, wide_text);
    REQUIRE(text.Buffer == wide_text && text.Length == 2 * sizeof(WCHAR) &&
        text.MaximumLength == 3 * sizeof(WCHAR));
    for (mode = 0; mode != 2; ++mode) {
        REQUIRE(RtlEqualUnicodeString(&unicode, &unicode, (BOOLEAN)mode));
        REQUIRE(RtlEqualUnicodeString(&unicode, &empty, (BOOLEAN)mode));
        REQUIRE(RtlEqualUnicodeString(&empty, &unicode, (BOOLEAN)mode));
        REQUIRE(RtlEqualUnicodeString(&empty, &empty, (BOOLEAN)mode));
        REQUIRE(!RtlEqualUnicodeString(&unicode, &text, (BOOLEAN)mode));
        REQUIRE(RtlEqualUnicodeString(&text, &text, (BOOLEAN)mode));
    }
    puts("PASS XP NULL/empty/nonempty counted-string initialization and equality");
    return 0;
}

int main(void)
{
    WCHAR text[] = { 0xe9, 0 }, bad[] = { 0xd800, 0 };
    UNICODE_STRING source = { 2, sizeof(text), text };
    char buffer[8], expected[8];
    ANSI_STRING output = { 0, sizeof(buffer), buffer };
    REQUIRE(string_initialization() == 0);
    REQUIRE(environment_lifetime() == 0);
    int length = WideCharToMultiByte(CP_OEMCP, 0, text, 1, expected, sizeof(expected), NULL, NULL);
    REQUIRE(length > 0);
    memset(buffer, 0x55, sizeof(buffer));
    output.MaximumLength = (USHORT)length;
    REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == 0);
    REQUIRE(output.Length == length && output.MaximumLength == length);
    REQUIRE(!memcmp(buffer, expected, length) && buffer[length] == 0x55);
    output.MaximumLength = (USHORT)(length - 1);
    memset(buffer, 0x55, sizeof(buffer));
    REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == STATUS_BUFFER_OVERFLOW);
    REQUIRE(output.Length == length && buffer[0] == 0x55);
    output.Buffer = NULL; output.MaximumLength = 0;
    REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, TRUE) == 0);
    REQUIRE(output.Length == length && output.MaximumLength == length && !memcmp(output.Buffer, expected, length));
    RtlFreeAnsiString(&output);
    output.Buffer = buffer; output.MaximumLength = sizeof(buffer);
    source.Length = 0;
    REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == 0);
    REQUIRE(!output.Buffer && !output.Length && !output.MaximumLength);
    source.Length = 2; output.Buffer = buffer; output.MaximumLength = sizeof(buffer);
    memset(buffer, 0x55, sizeof(buffer));
    REQUIRE(RtlUnicodeStringToOemString(&output, &source, FALSE) == 0);
    REQUIRE(output.Length == length && !memcmp(buffer, expected, length) && buffer[length] == 0);
    source.Length = 1;
    REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == STATUS_INVALID_PARAMETER);
    source.Length = 2; source.Buffer = bad;
    if (GetOEMCP() != CP_UTF8) {
        REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == STATUS_UNMAPPABLE_CHARACTER);
        output.Buffer = NULL; output.MaximumLength = 0;
        REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, TRUE) == STATUS_UNMAPPABLE_CHARACTER);
        REQUIRE(output.Buffer == NULL);
    }
    puts("PASS counted OEM bytes, exact fit, overflow, allocation, empty input, terminator distinction and conversion errors");
    return 0;
}
