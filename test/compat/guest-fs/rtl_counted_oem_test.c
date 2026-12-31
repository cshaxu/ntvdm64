#define WIN32_NO_STATUS
#include <windows.h>
#include <winternl.h>
#undef WIN32_NO_STATUS
#include <ntstatus.h>
#include <stdio.h>
#include <string.h>
#include "compat/runtime/thread_context_interface.h"
PVOID NTAPI RtlAllocateHeap(PVOID, ULONG, SIZE_T);
BOOLEAN NTAPI RtlFreeHeap(PVOID, ULONG, PVOID);
NTSTATUS NTAPI compat_runtime_support_oem_to_unicode(PUNICODE_STRING, PCOEM_STRING, BOOLEAN);
NTSTATUS NTAPI RtlOemStringToUnicodeString(PUNICODE_STRING, PCOEM_STRING, BOOLEAN);
#include "compat/guest-fs/guest_oem_conversion_interface.h"
BOOLEAN NTAPI RtlEqualUnicodeString(PCUNICODE_STRING, PCUNICODE_STRING, BOOLEAN);
#define COMPAT_GUEST_FS_TEST_REQUIRE(x) do { if (!(x)) { printf("FAIL line %d\n", __LINE__); return 1; } } while (0)

static DWORD WINAPI compat_guest_fs_test_check_thread_state(PVOID main_teb)
{
    SetLastError(0xe0447015);
    compat_runtime_support_teb_ptr teb = compat_runtime_current_teb();
    COMPAT_GUEST_FS_TEST_REQUIRE(GetLastError() == 0xe0447015);
    COMPAT_GUEST_FS_TEST_REQUIRE(teb != main_teb && teb->ClientId.UniqueThread == (HANDLE)(ULONG_PTR)GetCurrentThreadId());
    SetLastError(0xe0447016);
    COMPAT_GUEST_FS_TEST_REQUIRE(teb == compat_runtime_current_teb() && GetLastError() == 0xe0447016);
    return 0;
}

static int compat_guest_fs_test_thread_isolation(void)
{
    compat_runtime_support_teb_ptr main_teb = compat_runtime_current_teb();
    HANDLE thread = CreateThread(NULL, 0, compat_guest_fs_test_check_thread_state, main_teb, 0, NULL);
    DWORD result;
    COMPAT_GUEST_FS_TEST_REQUIRE(thread != NULL);
    COMPAT_GUEST_FS_TEST_REQUIRE(WaitForSingleObject(thread, 10000) == WAIT_OBJECT_0);
    COMPAT_GUEST_FS_TEST_REQUIRE(GetExitCodeThread(thread, &result));
    CloseHandle(thread);
    COMPAT_GUEST_FS_TEST_REQUIRE(result == 0 && main_teb == compat_runtime_current_teb());
    puts("PASS thread-local TEB and cold/warm last error");
    return 0;
}

/* XP x86 stringsp.asm distinguishes NULL from a non-NULL empty string. */
static int compat_guest_fs_test_string_initialization(void)
{
    ANSI_STRING ansi;
    UNICODE_STRING unicode, empty, text, counted;
    static CHAR large_ansi[65536];
    static WCHAR large_wide[32769];
    unsigned mode;
    char narrow_empty[] = "", narrow_text[] = "ab";
    WCHAR wide_empty[] = L"", wide_text[] = L"ab";
    RtlInitAnsiString(&ansi, NULL);
    COMPAT_GUEST_FS_TEST_REQUIRE(!ansi.Buffer && !ansi.Length && !ansi.MaximumLength);
    RtlInitAnsiString(&ansi, narrow_empty);
    COMPAT_GUEST_FS_TEST_REQUIRE(ansi.Buffer == narrow_empty && !ansi.Length && ansi.MaximumLength == 1);
    RtlInitAnsiString(&ansi, narrow_text);
    COMPAT_GUEST_FS_TEST_REQUIRE(ansi.Buffer == narrow_text && ansi.Length == 2 && ansi.MaximumLength == 3);
    RtlInitString(&ansi, NULL);
    COMPAT_GUEST_FS_TEST_REQUIRE(!ansi.Buffer && !ansi.Length && !ansi.MaximumLength);
    RtlInitString(&ansi, narrow_empty);
    COMPAT_GUEST_FS_TEST_REQUIRE(ansi.Buffer == narrow_empty && !ansi.Length && ansi.MaximumLength == 1);
    RtlInitString(&ansi, narrow_text);
    COMPAT_GUEST_FS_TEST_REQUIRE(ansi.Buffer == narrow_text && ansi.Length == 2 && ansi.MaximumLength == 3);
    RtlInitUnicodeString(&unicode, NULL);
    COMPAT_GUEST_FS_TEST_REQUIRE(!unicode.Buffer && !unicode.Length && !unicode.MaximumLength);
    RtlInitUnicodeString(&empty, wide_empty);
    COMPAT_GUEST_FS_TEST_REQUIRE(empty.Buffer == wide_empty && !empty.Length && empty.MaximumLength == sizeof(WCHAR));
    RtlInitUnicodeString(&text, wide_text);
    COMPAT_GUEST_FS_TEST_REQUIRE(text.Buffer == wide_text && text.Length == 2 * sizeof(WCHAR) &&
        text.MaximumLength == 3 * sizeof(WCHAR));
    for (mode = 0; mode != 2; ++mode) {
        COMPAT_GUEST_FS_TEST_REQUIRE(RtlEqualUnicodeString(&unicode, &unicode, (BOOLEAN)mode));
        COMPAT_GUEST_FS_TEST_REQUIRE(RtlEqualUnicodeString(&unicode, &empty, (BOOLEAN)mode));
        COMPAT_GUEST_FS_TEST_REQUIRE(RtlEqualUnicodeString(&empty, &unicode, (BOOLEAN)mode));
        COMPAT_GUEST_FS_TEST_REQUIRE(RtlEqualUnicodeString(&empty, &empty, (BOOLEAN)mode));
        COMPAT_GUEST_FS_TEST_REQUIRE(!RtlEqualUnicodeString(&unicode, &text, (BOOLEAN)mode));
        COMPAT_GUEST_FS_TEST_REQUIRE(RtlEqualUnicodeString(&text, &text, (BOOLEAN)mode));
    }
    counted = text;
    counted.Buffer = L"ABx";
    COMPAT_GUEST_FS_TEST_REQUIRE(!RtlEqualUnicodeString(&text, &counted, FALSE));
    COMPAT_GUEST_FS_TEST_REQUIRE(RtlEqualUnicodeString(&text, &counted, TRUE));
    /* A USHORT byte count must still leave room for the terminator. */
    memset(large_ansi, 'x', sizeof(large_ansi) - 1);
    RtlInitAnsiString(&ansi, large_ansi);
    COMPAT_GUEST_FS_TEST_REQUIRE(ansi.Length == 65534 && ansi.MaximumLength == 65535);
    memset(large_wide, 1, sizeof(large_wide) - sizeof(WCHAR));
    RtlInitUnicodeString(&unicode, large_wide);
    COMPAT_GUEST_FS_TEST_REQUIRE(unicode.Length == 65532 && unicode.MaximumLength == 65534);
    puts("PASS XP NULL/empty/nonempty counted-string initialization and equality");
    return 0;
}

static int compat_guest_fs_test_heap_and_conversion(void)
{
    HANDLE heap = HeapCreate(0, 0, 0);
    BYTE zero[32] = {0};
    PVOID data;
    CHAR bytes[] = { 'a', 0, 'b', 'X' };
    ANSI_STRING input = { 3, 3, bytes }, result = {0};
    UNICODE_STRING wide = {0};
    compat_runtime_support_teb_ptr teb = compat_runtime_current_teb();
    WCHAR borrowed[] = L"x";
    COMPAT_GUEST_FS_TEST_REQUIRE(heap != NULL);
    data = RtlAllocateHeap(heap, HEAP_ZERO_MEMORY, sizeof(zero));
    COMPAT_GUEST_FS_TEST_REQUIRE(data && !memcmp(data, zero, sizeof(zero)));
    COMPAT_GUEST_FS_TEST_REQUIRE(RtlFreeHeap(heap, 0, data));
    data = RtlAllocateHeap(heap, 0, 0);
    COMPAT_GUEST_FS_TEST_REQUIRE(data && RtlFreeHeap(heap, 0, data));
    COMPAT_GUEST_FS_TEST_REQUIRE(HeapDestroy(heap));

    COMPAT_GUEST_FS_TEST_REQUIRE(RtlAnsiStringToUnicodeString(&wide, &input, TRUE) == 0);
    COMPAT_GUEST_FS_TEST_REQUIRE(wide.Length == 6 && !memcmp(wide.Buffer, L"a\0b", 8));
    COMPAT_GUEST_FS_TEST_REQUIRE(RtlUnicodeStringToAnsiString(&result, &wide, TRUE) == 0);
    COMPAT_GUEST_FS_TEST_REQUIRE(result.Length == 3 && !memcmp(result.Buffer, "a\0b", 4));
    RtlFreeAnsiString(&result);
    RtlFreeUnicodeString(&wide);
    COMPAT_GUEST_FS_TEST_REQUIRE(RtlOemStringToUnicodeString(&wide, &input, TRUE) == 0);
    COMPAT_GUEST_FS_TEST_REQUIRE(wide.Length == 6 && !memcmp(wide.Buffer, L"a\0b", 8));
    COMPAT_GUEST_FS_TEST_REQUIRE(RtlUnicodeStringToOemString(&result, &wide, TRUE) == 0);
    COMPAT_GUEST_FS_TEST_REQUIRE(result.Length == 3 && !memcmp(result.Buffer, "a\0b", 4));
    RtlFreeOemString(&result);
    RtlFreeUnicodeString(&wide);

    /* OEMUNI reuses its private TEB string after borrowing caller memory. */
    RtlInitUnicodeString(&teb->StaticUnicodeString, borrowed);
    COMPAT_GUEST_FS_TEST_REQUIRE(compat_runtime_support_oem_to_unicode(&teb->StaticUnicodeString, &input, FALSE) == 0);
    COMPAT_GUEST_FS_TEST_REQUIRE(teb->StaticUnicodeString.Buffer == teb->StaticUnicodeBuffer &&
        teb->StaticUnicodeString.Length == 6 && !memcmp(teb->StaticUnicodeBuffer, L"a\0b", 8));
    COMPAT_GUEST_FS_TEST_REQUIRE(borrowed[0] == L'x' && borrowed[1] == 0);
    return 0;
}

int main(void)
{
    WCHAR text[] = { 0xe9, 0 }, bad[] = { 0xd800, 0 };
    UNICODE_STRING source = { 2, sizeof(text), text };
    char buffer[8], expected[8];
    ANSI_STRING output = { 0, sizeof(buffer), buffer };
    COMPAT_GUEST_FS_TEST_REQUIRE(compat_guest_fs_test_string_initialization() == 0);
    COMPAT_GUEST_FS_TEST_REQUIRE(compat_guest_fs_test_thread_isolation() == 0);
    COMPAT_GUEST_FS_TEST_REQUIRE(compat_guest_fs_test_heap_and_conversion() == 0);
    int length = WideCharToMultiByte(CP_OEMCP, 0, text, 1, expected, sizeof(expected), NULL, NULL);
    COMPAT_GUEST_FS_TEST_REQUIRE(length > 0 && RtlUnicodeStringToOemSize(&source) == (ULONG)length + 1);
    memset(buffer, 0x55, sizeof(buffer));
    output.MaximumLength = (USHORT)length;
    COMPAT_GUEST_FS_TEST_REQUIRE(RtlUnicodeStringToOemString(&output, &source, FALSE) == STATUS_BUFFER_OVERFLOW);
    COMPAT_GUEST_FS_TEST_REQUIRE(buffer[0] == 0x55);
    COMPAT_GUEST_FS_TEST_REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == 0);
    COMPAT_GUEST_FS_TEST_REQUIRE(output.Length == length && output.MaximumLength == length);
    COMPAT_GUEST_FS_TEST_REQUIRE(!memcmp(buffer, expected, length) && buffer[length] == 0x55);
    output.MaximumLength = (USHORT)(length - 1);
    memset(buffer, 0x55, sizeof(buffer));
    COMPAT_GUEST_FS_TEST_REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == STATUS_BUFFER_OVERFLOW);
    COMPAT_GUEST_FS_TEST_REQUIRE(output.Length == length && buffer[0] == 0x55);
    output.Buffer = NULL; output.MaximumLength = 0;
    COMPAT_GUEST_FS_TEST_REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, TRUE) == 0);
    COMPAT_GUEST_FS_TEST_REQUIRE(output.Length == length && output.MaximumLength == length && !memcmp(output.Buffer, expected, length));
    RtlFreeAnsiString(&output);
    output.Buffer = buffer; output.MaximumLength = sizeof(buffer);
    source.Length = 0;
    COMPAT_GUEST_FS_TEST_REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == 0);
    COMPAT_GUEST_FS_TEST_REQUIRE(!output.Buffer && !output.Length && !output.MaximumLength);
    source.Length = 2; output.Buffer = buffer; output.MaximumLength = sizeof(buffer);
    memset(buffer, 0x55, sizeof(buffer));
    COMPAT_GUEST_FS_TEST_REQUIRE(RtlUnicodeStringToOemString(&output, &source, FALSE) == 0);
    COMPAT_GUEST_FS_TEST_REQUIRE(output.Length == length && !memcmp(buffer, expected, length) && buffer[length] == 0);
    source.Length = 1;
    COMPAT_GUEST_FS_TEST_REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == STATUS_INVALID_PARAMETER);
    source.Length = 2; source.Buffer = bad;
    if (GetOEMCP() != CP_UTF8) {
        COMPAT_GUEST_FS_TEST_REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, FALSE) == STATUS_UNMAPPABLE_CHARACTER);
        output.Buffer = NULL; output.MaximumLength = 0;
        COMPAT_GUEST_FS_TEST_REQUIRE(RtlUnicodeStringToCountedOemString(&output, &source, TRUE) == STATUS_UNMAPPABLE_CHARACTER);
        COMPAT_GUEST_FS_TEST_REQUIRE(output.Buffer == NULL);
    }
    puts("PASS counted OEM bytes, exact fit, overflow, allocation, empty input, terminator distinction and conversion errors");
    return 0;
}
