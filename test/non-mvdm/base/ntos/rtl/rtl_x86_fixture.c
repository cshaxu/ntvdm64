#include <windows.h>
#include <nt.h>
#include <ntrtl.h>
#include <userenvp.h>
NTSYSAPI ULONG NTAPI RtlNtStatusToDosErrorNoTeb(NTSTATUS);
NTSYSAPI ULONG NTAPI RtlUnicodeStringToOemSize(PCUNICODE_STRING);
#include <stdio.h>
#include <wchar.h>

/* Read the host environment independently of the production setter. */
NTSYSAPI NTSTATUS NTAPI RtlQueryEnvironmentVariable_U(PVOID, PUNICODE_STRING, PUNICODE_STRING);

static int non_mvdm_rtl_test_expect(int condition, int code)
{
    return condition ? 0 : code;
}


static int non_mvdm_rtl_test_query_is(PVOID block, PCWSTR key, PCWSTR expected)
{
    WCHAR buffer[MAX_PATH + 2];
    UNICODE_STRING name, value = {0, sizeof(buffer), buffer};
    RtlInitUnicodeString(&name, key);
    memset(buffer, 0xff, sizeof(buffer));
    return NT_SUCCESS(RtlQueryEnvironmentVariable_U(block, &name, &value)) &&
        value.Length == wcslen(expected) * sizeof(WCHAR) &&
        !memcmp(buffer, expected, value.Length + sizeof(WCHAR));
}

static int non_mvdm_rtl_test_environment_contract(void)
{
    static const WCHAR expected[] = L"=O:=O:\\\x6d4b\x8bd5\0EMPTY=\0RTL=two\0";
    WCHAR cwd[MAX_PATH+2], image[MAX_PATH], large[5001];
    WCHAR marker[] = L"NTVDM_FIXTURE_RTL_CLONE";
    PVOID block = NULL;
    UNICODE_STRING name, value;
    DWORD n = GetCurrentDirectoryW(MAX_PATH, cwd);
    if (!n || n >= MAX_PATH) return 109;
    if (cwd[n-1] != L'\\') { cwd[n++] = L'\\'; cwd[n] = 0; }
    if (!non_mvdm_rtl_test_query_is(NULL, L"__CD__", cwd)) return 110;
    n = GetModuleFileNameW(NULL, image, MAX_PATH);
    if (!n || n >= MAX_PATH || !wcsrchr(image, L'\\')) return 111;
    wcsrchr(image, L'\\')[1] = 0;
    if (!non_mvdm_rtl_test_query_is(NULL, L"__APPDIR__", image)) return 112;
    if (!SetCurrentDirectoryW(image) || !non_mvdm_rtl_test_query_is(NULL, L"__CD__", image) ||
        !SetCurrentDirectoryW(cwd)) return 113;

    /* Inheritance reads the current process once. Later changes in either
     * block must leave the other untouched. */
    if (!SetEnvironmentVariableW(marker, L"before")) return 18;
    if (!NT_SUCCESS(RtlCreateEnvironment(TRUE, &block)) || !block) return 19;
    if (!SetEnvironmentVariableW(marker, L"after") ||
        !non_mvdm_rtl_test_query_is(block, marker, L"before")) return 20;
    RtlInitUnicodeString(&name, marker);
    if (!NT_SUCCESS(RtlSetEnvironmentVariable(&block, &name, NULL)) ||
        !non_mvdm_rtl_test_query_is(NULL, marker, L"after")) return 21;
    if (!SetEnvironmentVariableW(marker, NULL) ||
        !NT_SUCCESS(RtlDestroyEnvironment(block))) return 22;

    if (!NT_SUCCESS(RtlCreateEnvironment(FALSE, &block))) return 23;
    wmemset(large, L'x', ARRAYSIZE(large)-1);
    large[ARRAYSIZE(large)-1] = 0;
    RtlInitUnicodeString(&name, L"RTL");
    RtlInitUnicodeString(&value, large);
    if (!NT_SUCCESS(RtlSetEnvironmentVariable(&block, &name, &value))) return 114;
    value.Length = 0;
    value.MaximumLength = sizeof(WCHAR);
    if (RtlQueryEnvironmentVariable_U(block, &name, &value) != STATUS_BUFFER_TOO_SMALL ||
        value.Length != sizeof(large) - sizeof(WCHAR)) return 115;
    RtlInitUnicodeString(&value, L"two");
    if (!NT_SUCCESS(RtlSetEnvironmentVariable(&block, &name, &value)) ||
        !non_mvdm_rtl_test_query_is(block, L"rtl", L"two")) return 116;
    RtlInitUnicodeString(&name, L"=O:");
    RtlInitUnicodeString(&value, L"O:\\\x6d4b\x8bd5");
    if (!NT_SUCCESS(RtlSetEnvironmentVariable(&block, &name, &value))) return 117;
    RtlInitUnicodeString(&name, L"EMPTY");
    RtlInitUnicodeString(&value, L"");
    if (!NT_SUCCESS(RtlSetEnvironmentVariable(&block, &name, &value)) ||
        memcmp(block, expected, sizeof(expected))) return 118;
    return NT_SUCCESS(RtlDestroyEnvironment(block)) ? 0 : 119;
}

static int non_mvdm_rtl_test_status_contract(void)
{
    static const struct { ULONG status, error; } cases[] = {
        { 0xC0000225, ERROR_NOT_FOUND }, { STATUS_NO_MEMORY, ERROR_NOT_ENOUGH_MEMORY },
        { 0x80070005, ERROR_ACCESS_DENIED }, { 0xE1234567, 0xE1234567 },
        { 0xC00100A5, 0xA5 }, { 0xC0FFEE00, ERROR_MR_MID_NOT_FOUND },
#ifdef _WIN64
        { 0xC000000E, ERROR_FILE_NOT_FOUND }, { 0xD000000E, ERROR_FILE_NOT_FOUND },
        { 0xC000022A, 0xC000022A }, { 0xD000022A, 0xC000022A },
        { 0xC000022B, 0xC000022B }, { 0xD000022B, 0xC000022B },
        { 0xC0000253, ERROR_INTERNAL_ERROR },
#endif
        /* One tagged override distinguishes the x86 guest export at link time. */
        { 0xD0000253, ERROR_INTERNAL_ERROR }
    };
    typedef NTSTATUS (NTAPI *non_mvdm_rtl_test_get_status)(void);
    typedef ULONG (NTAPI *non_mvdm_rtl_test_convert_status)(NTSTATUS);
    HMODULE dll = GetModuleHandleW(L"ntdll.dll");
    non_mvdm_rtl_test_get_status last = (non_mvdm_rtl_test_get_status)GetProcAddress(dll, "RtlGetLastNtStatus");
    non_mvdm_rtl_test_convert_status native = (non_mvdm_rtl_test_convert_status)GetProcAddress(dll, "RtlNtStatusToDosError");
#ifndef _WIN64
    guest_teb_view *teb = compat_runtime_guest_current_teb();
#endif
    unsigned i;
    if (!last || !native) return 24;
    native(STATUS_BUFFER_OVERFLOW);
    SetLastError(0x12345678);
    for (i = 0; i < ARRAYSIZE(cases); ++i) {
        NTSTATUS input = (NTSTATUS)cases[i].status;
#ifdef _WIN64
        /* Native callers own the host TEB. The guest export is x86 only. */
        ULONG expected = RtlNtStatusToDosErrorNoTeb(input);
        if (i < 6 && expected != cases[i].error) return 25;
        if (RtlNtStatusToDosError(input) != expected || last() != input ||
            GetLastError() != 0x12345678) return 26;
#else
        if (RtlNtStatusToDosError(input) != cases[i].error) return 25;
        if (teb->LastStatusValue != input || last() != STATUS_BUFFER_OVERFLOW ||
            GetLastError() != 0x12345678) return 26;
#endif
    }
#ifdef _WIN64
    if (RtlNtStatusToDosErrorNoTeb(STATUS_NO_MEMORY) != ERROR_NOT_ENOUGH_MEMORY ||
        (ULONG)last() != cases[i-1].status || GetLastError() != 0x12345678) return 30;
#else
    if (RtlNtStatusToDosErrorNoTeb(STATUS_NO_MEMORY) != ERROR_NOT_ENOUGH_MEMORY ||
        (ULONG)teb->LastStatusValue != cases[i-1].status || last() != STATUS_BUFFER_OVERFLOW ||
        GetLastError() != 0x12345678) return 30;
#endif
    return 0;
}

#ifndef RTL_ENVIRONMENT_ONLY
static int non_mvdm_rtl_test_scalar_contract(void)
{
    static const ULONGLONG dividends[] = {
        0, 1, 0xffffffffULL, 0x100000000ULL, 0x8000000000000000ULL, ~0ULL
    };
    static const ULONG divisors[] = {1, 3, 0x80000000u, 0xffffffffu};
    static const LONG multipliers[] = {0, 1, -1, 3, -7, (-2147483647 - 1)};
    unsigned i, j;

    for (i = 0; i < ARRAYSIZE(dividends); ++i) {
        LARGE_INTEGER value;
        value.QuadPart = (LONGLONG)dividends[i];
        for (j = 0; j < ARRAYSIZE(divisors); ++j) {
            ULONG remainder = 0;
            ULONGLONG quotient = dividends[i] / divisors[j];
            if ((ULONGLONG)RtlExtendedLargeIntegerDivide(value, divisors[j], &remainder).QuadPart != quotient ||
                remainder != dividends[i] % divisors[j] ||
                (ULONGLONG)RtlExtendedLargeIntegerDivide(value, divisors[j], NULL).QuadPart != quotient)
                return 71;
        }
        for (j = 0; j < ARRAYSIZE(multipliers); ++j) {
            /* Unsigned arithmetic specifies the low 64 bits even on overflow. */
            ULONGLONG product = dividends[i] * (ULONGLONG)multipliers[j];
            if ((ULONGLONG)RtlExtendedIntegerMultiply(value, multipliers[j]).QuadPart != product)
                return 72;
        }
    }
    for (i = 0; i < sizeof(ULONG); ++i) {
        for (j = 0; j <= 17; ++j) {
            BYTE buffer[32], expected[32];
            ULONG pattern = 0x12345678;
            unsigned k;
            memset(buffer, 0xa5, sizeof(buffer));
            memset(expected, 0xa5, sizeof(expected));
            for (k = 0; k < j / sizeof(pattern); ++k)
                memcpy(expected + i + k * sizeof(pattern), &pattern, sizeof(pattern));
            RtlFillMemoryUlong(buffer + i, j, pattern);
            if (memcmp(buffer, expected, sizeof(buffer)) ||
                RtlCompareMemory(buffer, expected, sizeof(buffer)) != sizeof(buffer)) return 74;
            expected[i + j] ^= 1;
            if (RtlCompareMemory(buffer, expected, sizeof(buffer)) != i + j) return 75;
        }
    }
    puts("PASS native RTL scalar behavior");
    return 0;
}
#endif

int main(void)
{
#ifndef RTL_ENVIRONMENT_ONLY
    LARGE_INTEGER dividend;
    LARGE_INTEGER quotient;
    LARGE_INTEGER product;
    ULONG remainder = 0;
    ULONG words[2] = { 0x11111111u, 0x22222222u };
#endif
    PVOID environment = NULL;
    UNICODE_STRING name;
    UNICODE_STRING value;
    WCHAR queryBuffer[16];
    NTSTATUS status;
    int result;

    {
        WCHAR output[4];
        UNICODE_STRING unicode = {0, sizeof(output), output};
        OEM_STRING oem;
        RtlInitAnsiString(&oem, "abc");
        if (!NT_SUCCESS(RtlOemStringToUnicodeString(&unicode, &oem, FALSE)) ||
            unicode.Length != 6 || wcscmp(output, L"abc") ||
            RtlUnicodeStringToOemSize(&unicode) != 4) return 103;
    }

    /* Original list macros must preserve both directions and the removed node,
     * including singleton-to-empty and head/tail insertion. */
    {
        LIST_ENTRY head, first, second;
        PLIST_ENTRY removed;
        InitializeListHead(&head);
        if (!IsListEmpty(&head)) return 60;
        InsertTailList(&head, &first);
        InsertHeadList(&head, &second);
        if (head.Flink != &second || head.Blink != &first ||
            second.Flink != &first || first.Blink != &second) return 61;
        removed = RemoveHeadList(&head);
        if (removed != &second || head.Flink != &first ||
            first.Blink != &head) return 62;
        RemoveEntryList(&first);
        if (!IsListEmpty(&head) || head.Blink != &head) return 63;
    }


#ifndef RTL_ENVIRONMENT_ONLY
    result = non_mvdm_rtl_test_scalar_contract();
    if (result != 0) return result;

    dividend.HighPart = 1;
    dividend.LowPart = 0;
    quotient = RtlExtendedLargeIntegerDivide(dividend, 3u, &remainder);
    result = non_mvdm_rtl_test_expect(quotient.QuadPart == 0x55555555ULL, 1);
    if (result != 0) return result;
    result = non_mvdm_rtl_test_expect(remainder == 1u, 2);
    if (result != 0) return result;

    dividend.QuadPart = (LONGLONG)0x8000000000000000ULL;
    quotient = RtlExtendedLargeIntegerDivide(dividend, 3u, &remainder);
    result = non_mvdm_rtl_test_expect((ULONGLONG)quotient.QuadPart == 0x2AAAAAAAAAAAAAAAULL,
        3);
    if (result != 0) return result;
    result = non_mvdm_rtl_test_expect(remainder == 2u, 4);
    if (result != 0) return result;

    dividend.QuadPart = -3;
    product = RtlExtendedIntegerMultiply(dividend, -7);
    result = non_mvdm_rtl_test_expect(product.QuadPart == 21, 5);
    if (result != 0) return result;

    RtlFillMemoryUlong(words, 6u, 0xA1B2C3D4u);
    result = non_mvdm_rtl_test_expect(words[0] == 0xA1B2C3D4u, 6);
    if (result != 0) return result;
    result = non_mvdm_rtl_test_expect(words[1] == 0x22222222u, 7);
    if (result != 0) return result;

#endif
    status = RtlCreateEnvironment(FALSE, &environment);
    result = non_mvdm_rtl_test_expect(NT_SUCCESS(status) && environment != NULL, 8);
    if (result != 0) return result;
    RtlInitUnicodeString(&name, L"RTL_FIXTURE");
    RtlInitUnicodeString(&value, L"one");
    status = RtlSetEnvironmentVariable(&environment, &name, &value);
    if (!NT_SUCCESS(status)) fprintf(stderr, "first environment set failed: %08lx\n", (unsigned long)status);
    result = non_mvdm_rtl_test_expect(NT_SUCCESS(status), 9);
    if (result != 0) return result;
    RtlInitUnicodeString(&value, L"two");
    status = RtlSetEnvironmentVariable(&environment, &name, &value);
    result = non_mvdm_rtl_test_expect(NT_SUCCESS(status), 10);
    if (result != 0) return result;
    value.Buffer = queryBuffer;
    value.Length = 0;
    value.MaximumLength = (USHORT)sizeof(queryBuffer);
    status = RtlQueryEnvironmentVariable_U(environment, &name, &value);
    result = non_mvdm_rtl_test_expect(NT_SUCCESS(status) && value.Length == 6 &&
                    queryBuffer[0] == L't' && queryBuffer[1] == L'w' &&
                    queryBuffer[2] == L'o', 11);
    if (result != 0) return result;
    status = RtlSetEnvironmentVariable(&environment, &name, NULL);
    result = non_mvdm_rtl_test_expect(NT_SUCCESS(status), 12);
    if (result != 0) return result;
    status = RtlQueryEnvironmentVariable_U(environment, &name, &value);
    result = non_mvdm_rtl_test_expect(status == STATUS_VARIABLE_NOT_FOUND, 13);
    if (result != 0) return result;

    RtlInitUnicodeString(&name, L"");
    status = RtlSetEnvironmentVariable(&environment, &name, &value);
    result = non_mvdm_rtl_test_expect(status == STATUS_INVALID_PARAMETER, 14);
    if (result != 0) return result;
    RtlInitUnicodeString(&name, L"RTL=INVALID");
    status = RtlSetEnvironmentVariable(&environment, &name, &value);
    result = non_mvdm_rtl_test_expect(status == STATUS_INVALID_PARAMETER, 15);
    if (result != 0) return result;
    RtlInitUnicodeString(&name, L"RTL_FIXTURE");
    status = RtlQueryEnvironmentVariable_U(environment, &name, &value);
    result = non_mvdm_rtl_test_expect(status == STATUS_VARIABLE_NOT_FOUND, 16);
    if (result != 0) return result;
    status = RtlDestroyEnvironment(environment);
    result = non_mvdm_rtl_test_expect(NT_SUCCESS(status), 17);
    if (result != 0) return result;

    result = non_mvdm_rtl_test_environment_contract();
    if (result) return result;
    result = non_mvdm_rtl_test_status_contract();
    if (result) return result;
    puts("PASS RTL environment and status");

#ifndef RTL_ENVIRONMENT_ONLY
    __try {
        (void)RtlExtendedLargeIntegerDivide(dividend, 0u, NULL);
        return 31;
    } __except (GetExceptionCode() == STATUS_INTEGER_DIVIDE_BY_ZERO ?
                    EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return 0;
    }
#else
    /* The launcher does not link x86 arithmetic. */
    return 0;
#endif
}
