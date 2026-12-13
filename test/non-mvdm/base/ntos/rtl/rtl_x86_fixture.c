#include <windows.h>
#include <nt.h>
#include <ntrtl.h>
#include <stdio.h>
#include "compat/include/environapi.h"

static int expect(int condition, int code)
{
    return condition ? 0 : code;
}


/* The fixture supplies a minimal private PEB because environ.c consults it
 * for cache identity even when callers pass an explicit environment block.
 * The selected worker provides the real private-PEB ingress. */
POPENNT_SUPPORT_PEB NTAPI NtCurrentPeb(void)
{
    static OPENNT_SUPPORT_PROCESS_PARAMETERS parameters;
    static OPENNT_SUPPORT_PEB peb;

    peb.ProcessParameters = &parameters;
    peb.ProcessHeap = GetProcessHeap();
    return &peb;
}

/* error.c has the same finite private-TEB requirement as the worker. */
POPENNT_SUPPORT_TEB NTAPI opennt_support_current_teb(void)
{
    static OPENNT_SUPPORT_TEB teb;
    return &teb;
}

static POPENNT_SUPPORT_PROCESS_PARAMETERS fixture_parameters(void)
{
    return NtCurrentPeb()->ProcessParameters;
}

#ifndef OPENNT_ENVIRONMENT_ONLY
typedef LARGE_INTEGER (NTAPI *rtl_divide)(LARGE_INTEGER, ULONG, PULONG);
typedef LARGE_INTEGER (NTAPI *rtl_multiply)(LARGE_INTEGER, LONG);
typedef VOID (NTAPI *rtl_fill_ulong)(PVOID, SIZE_T, ULONG);

static DWORD divide_fault(rtl_divide divide)
{
    LARGE_INTEGER dividend;
    DWORD code = 0;
    dividend.QuadPart = 17;
    __try {
        (void)divide(dividend, 0, NULL);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        code = GetExceptionCode();
    }
    return code;
}

static int compare_scalar_providers(void)
{
    static const ULONGLONG dividends[] = {
        0, 1, 0xffffffffULL, 0x100000000ULL, 0x8000000000000000ULL, ~0ULL
    };
    static const ULONG divisors[] = {1, 3, 0x80000000u, 0xffffffffu};
    static const LONG multipliers[] = {0, 1, -1, 3, -7, (-2147483647 - 1)};
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    rtl_divide divide = (rtl_divide)GetProcAddress(ntdll, "RtlExtendedLargeIntegerDivide");
    rtl_multiply multiply = (rtl_multiply)GetProcAddress(ntdll, "RtlExtendedIntegerMultiply");
    rtl_fill_ulong fill = (rtl_fill_ulong)GetProcAddress(ntdll, "RtlFillMemoryUlong");
    unsigned i, j;

    if (!divide || !multiply || !fill) return 70;
    for (i = 0; i < ARRAYSIZE(dividends); ++i) {
        LARGE_INTEGER value;
        value.QuadPart = (LONGLONG)dividends[i];
        for (j = 0; j < ARRAYSIZE(divisors); ++j) {
            ULONG old_rem = 0, new_rem = 0;
            LARGE_INTEGER old_result = RtlExtendedLargeIntegerDivide(value, divisors[j], &old_rem);
            LARGE_INTEGER new_result = divide(value, divisors[j], &new_rem);
            if (old_result.QuadPart != new_result.QuadPart || old_rem != new_rem ||
                divide(value, divisors[j], NULL).QuadPart != old_result.QuadPart) return 71;
        }
        for (j = 0; j < ARRAYSIZE(multipliers); ++j) {
            if (RtlExtendedIntegerMultiply(value, multipliers[j]).QuadPart !=
                multiply(value, multipliers[j]).QuadPart) return 72;
        }
    }
    if (divide_fault(RtlExtendedLargeIntegerDivide) != EXCEPTION_INT_DIVIDE_BY_ZERO ||
        divide_fault(divide) != EXCEPTION_INT_DIVIDE_BY_ZERO) return 73;
    for (i = 0; i < sizeof(ULONG); ++i) {
        for (j = 0; j <= 17; ++j) {
            ULONG old_buffer[8], new_buffer[8];
            memset(old_buffer, 0xa5, sizeof(old_buffer));
            memset(new_buffer, 0xa5, sizeof(new_buffer));
            RtlFillMemoryUlong((BYTE *)old_buffer + i, j, 0x12345678);
            fill((BYTE *)new_buffer + i, j, 0x12345678);
            if (memcmp(old_buffer, new_buffer, sizeof(old_buffer))) return 74;
        }
    }
    puts("PASS original and host RTL scalar behavior");
    return 0;
}
#endif

int main(void)
{
#ifndef OPENNT_ENVIRONMENT_ONLY
    LARGE_INTEGER dividend;
    LARGE_INTEGER quotient;
    LARGE_INTEGER product;
    ULONG remainder = 0;
    ULONG words[2] = { 0x11111111u, 0x22222222u };
#endif
    PVOID environment = NULL;
    PVOID clone = NULL;
    UNICODE_STRING name;
    UNICODE_STRING value;
    WCHAR queryBuffer[16];
    NTSTATUS status;
    int result;

    /* Original scalar conversions and fixed-width header layouts. */
    if (RtlConvertLongToLuid(-1).HighPart != -1 ||
        RtlConvertUlongToLuid(0xffffffffu).HighPart != 0) return 101;
    if (sizeof(STRING32) != 8 || sizeof(STRING64) != 16) return 102;
    {
        UNICODE_STRING unicode;
        OEM_STRING oem;
        RtlInitUnicodeString(&unicode, L"abc");
        RtlInitAnsiString(&oem, "abc");
        if (RtlUnicodeStringToOemSize(&unicode) != 4 ||
            RtlOemStringToUnicodeSize(&oem) != 8) return 103;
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


#ifndef OPENNT_ENVIRONMENT_ONLY
    result = compare_scalar_providers();
    if (result != 0) return result;

    dividend.HighPart = 1;
    dividend.LowPart = 0;
    quotient = RtlExtendedLargeIntegerDivide(dividend, 3u, &remainder);
    result = expect(quotient.QuadPart == 0x55555555ULL, 1);
    if (result != 0) return result;
    result = expect(remainder == 1u, 2);
    if (result != 0) return result;

    dividend.QuadPart = (LONGLONG)0x8000000000000000ULL;
    quotient = RtlExtendedLargeIntegerDivide(dividend, 3u, &remainder);
    result = expect((ULONGLONG)quotient.QuadPart == 0x2AAAAAAAAAAAAAAAULL,
        3);
    if (result != 0) return result;
    result = expect(remainder == 2u, 4);
    if (result != 0) return result;

    dividend.QuadPart = -3;
    product = RtlExtendedIntegerMultiply(dividend, -7);
    result = expect(product.QuadPart == 21, 5);
    if (result != 0) return result;

    RtlFillMemoryUlong(words, 6u, 0xA1B2C3D4u);
    result = expect(words[0] == 0xA1B2C3D4u, 6);
    if (result != 0) return result;
    result = expect(words[1] == 0x22222222u, 7);
    if (result != 0) return result;

#endif
    /* D11: exercise the imported original mutable MULTI_SZ implementation,
     * not the native NTDLL export with the same public spellings. */
    status = RtlCreateEnvironment(FALSE, &environment);
    result = expect(NT_SUCCESS(status) && environment != NULL, 8);
    if (result != 0) return result;
    /* XP pseudo variables remain source-owned; exercise both supplied fields. */
    RtlInitUnicodeString(&fixture_parameters()->CurrentDirectory.DosPath, L"C:\\WORK");
    RtlInitUnicodeString(&fixture_parameters()->ImagePathName, L"C:\\APP\\RUN.EXE");
    value.Buffer = queryBuffer;
    value.MaximumLength = sizeof(queryBuffer);
    value.Length = 0;
    RtlInitUnicodeString(&name, L"__CD__");
    status = RtlQueryEnvironmentVariable_U(NULL, &name, &value);
    if (!NT_SUCCESS(status) || value.Length != 14 || wcscmp(queryBuffer, L"C:\\WORK")) return 110;
    RtlInitUnicodeString(&fixture_parameters()->CurrentDirectory.DosPath, L"D:\\NEXT");
    status = RtlQueryEnvironmentVariable_U(NULL, &name, &value);
    if (!NT_SUCCESS(status) || value.Length != 14 || wcscmp(queryBuffer, L"D:\\NEXT")) return 113;
    RtlInitUnicodeString(&name, L"__APPDIR__");
    status = RtlQueryEnvironmentVariable_U(NULL, &name, &value);
    if (!NT_SUCCESS(status) || value.Length != 14 || wcscmp(queryBuffer, L"C:\\APP\\")) return 111;
    if (RtlNtStatusToDosError((NTSTATUS)0xC0000225L) != ERROR_NOT_FOUND) return 112;
    RtlInitUnicodeString(&name, L"RTL_FIXTURE");
    RtlInitUnicodeString(&value, L"one");
    status = RtlSetEnvironmentVariable(&environment, &name, &value);
    if (!NT_SUCCESS(status)) fprintf(stderr, "first environment set failed: %08lx\n", (unsigned long)status);
    result = expect(NT_SUCCESS(status), 9);
    if (result != 0) return result;
    RtlInitUnicodeString(&value, L"two");
    status = RtlSetEnvironmentVariable(&environment, &name, &value);
    result = expect(NT_SUCCESS(status), 10);
    if (result != 0) return result;
    value.Buffer = queryBuffer;
    value.Length = 0;
    value.MaximumLength = (USHORT)sizeof(queryBuffer);
    status = RtlQueryEnvironmentVariable_U(environment, &name, &value);
    result = expect(NT_SUCCESS(status) && value.Length == 6 &&
                    queryBuffer[0] == L't' && queryBuffer[1] == L'w' &&
                    queryBuffer[2] == L'o', 11);
    if (result != 0) return result;
    status = RtlSetEnvironmentVariable(&environment, &name, NULL);
    result = expect(NT_SUCCESS(status), 12);
    if (result != 0) return result;
    status = RtlQueryEnvironmentVariable_U(environment, &name, &value);
    result = expect(status == STATUS_VARIABLE_NOT_FOUND, 13);
    if (result != 0) return result;

    /* The original validates empty names and embedded '=' before it touches
     * the block.  These are source-owned failure outcomes, not adapter
     * policy. */
    RtlInitUnicodeString(&name, L"");
    status = RtlSetEnvironmentVariable(&environment, &name, &value);
    result = expect(status == STATUS_INVALID_PARAMETER, 14);
    if (result != 0) return result;
    RtlInitUnicodeString(&name, L"RTL=INVALID");
    status = RtlSetEnvironmentVariable(&environment, &name, &value);
    result = expect(status == STATUS_INVALID_PARAMETER, 15);
    if (result != 0) return result;
    RtlInitUnicodeString(&name, L"RTL_FIXTURE");
    status = RtlQueryEnvironmentVariable_U(environment, &name, &value);
    result = expect(status == STATUS_VARIABLE_NOT_FOUND, 16);
    if (result != 0) return result;
    status = RtlDestroyEnvironment(environment);
    result = expect(NT_SUCCESS(status), 17);
    if (result != 0) return result;

    /* Exercise the original TRUE clone path through the same private PEB
     * shape used by the standalone adapter. */
    status = RtlCreateEnvironment(FALSE, &environment);
    result = expect(NT_SUCCESS(status), 18);
    if (result != 0) return result;
    RtlInitUnicodeString(&name, L"RTL_CLONE");
    RtlInitUnicodeString(&value, L"present");
    status = RtlSetEnvironmentVariable(&environment, &name, &value);
    result = expect(NT_SUCCESS(status), 19);
    if (result != 0) return result;
    fixture_parameters()->Environment = environment;
    status = RtlCreateEnvironment(TRUE, &clone);
    result = expect(NT_SUCCESS(status) && clone != NULL && clone != environment, 20);
    if (result != 0) return result;
    value.Buffer = queryBuffer;
    value.Length = 0;
    value.MaximumLength = (USHORT)sizeof(queryBuffer);
    status = RtlQueryEnvironmentVariable_U(clone, &name, &value);
    result = expect(NT_SUCCESS(status) && value.Length == 14, 21);
    if (result != 0) return result;
    status = RtlDestroyEnvironment(clone);
    result = expect(NT_SUCCESS(status), 22);
    if (result != 0) return result;
    status = RtlDestroyEnvironment(environment);
    result = expect(NT_SUCCESS(status), 23);
    if (result != 0) return result;
    fixture_parameters()->Environment = NULL;

    /* D12: all mappings must come from imported error.c/error.h, while the
     * TEB-writing and NoTeb forms retain their distinct original contract. */
    result = expect(RtlNtStatusToDosError(STATUS_NO_MEMORY) ==
                    ERROR_NOT_ENOUGH_MEMORY, 24);
    if (result != 0) return result;
    result = expect(opennt_support_current_teb()->LastStatusValue ==
                    STATUS_NO_MEMORY, 25);
    if (result != 0) return result;
    result = expect(RtlNtStatusToDosError((NTSTATUS)0x80070005u) ==
                    ERROR_ACCESS_DENIED, 26);
    if (result != 0) return result;
    result = expect(RtlNtStatusToDosError((NTSTATUS)0xE1234567u) ==
                    0xE1234567u, 27);
    if (result != 0) return result;
    result = expect(RtlNtStatusToDosError((NTSTATUS)0xC00100A5u) == 0xA5u,
                    28);
    if (result != 0) return result;
    result = expect(RtlNtStatusToDosError((NTSTATUS)0xC0FFEE00u) ==
                    ERROR_MR_MID_NOT_FOUND, 29);
    if (result != 0) return result;
    opennt_support_current_teb()->LastStatusValue = STATUS_BUFFER_OVERFLOW;
    result = expect(RtlNtStatusToDosErrorNoTeb(STATUS_NO_MEMORY) ==
                    ERROR_NOT_ENOUGH_MEMORY &&
                    opennt_support_current_teb()->LastStatusValue ==
                    STATUS_BUFFER_OVERFLOW, 30);
    if (result != 0) return result;

#ifndef OPENNT_ENVIRONMENT_ONLY
    __try {
        (void)RtlExtendedLargeIntegerDivide(dividend, 0u, NULL);
        return 31;
    } __except (GetExceptionCode() == STATUS_INTEGER_DIVIDE_BY_ZERO ?
                    EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return 0;
    }
#else
    /* Native launcher selects environment/error, not x86 arithmetic bodies. */
    return 0;
#endif
}
