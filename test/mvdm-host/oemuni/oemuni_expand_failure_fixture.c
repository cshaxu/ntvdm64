#include <nt.h>
#include <ntrtl.h>
#include <nturtl.h>
#include <windows.h>
#include <oemuni.h>
#include <stdio.h>
#include <string.h>
#include "compat/include/guest_oem_bindings.h"

static int mvdm_host_oemuni_test_fail_stage;
static int mvdm_host_oemuni_test_borrowed_frees;
static int mvdm_host_oemuni_test_oem_calls;
static CHAR mvdm_host_oemuni_test_output[64];
static NTSTATUS NTAPI mvdm_host_oemuni_test_fail_ansi(PUNICODE_STRING dst, PANSI_STRING src, BOOLEAN allocate)
{
    if (mvdm_host_oemuni_test_fail_stage == 1) { dst->Buffer = NULL; return (NTSTATUS)0xc0000017; }
    return RtlAnsiStringToUnicodeString(dst, src, allocate);
}
static NTSTATUS NTAPI mvdm_host_oemuni_test_fail_oem(POEM_STRING dst, PUNICODE_STRING src, BOOLEAN allocate)
{
    ++mvdm_host_oemuni_test_oem_calls;
    if (mvdm_host_oemuni_test_fail_stage == 2) { dst->Buffer = NULL; return (NTSTATUS)0xc0000017; }
    return RtlUnicodeStringToOemString(dst, src, allocate);
}
static VOID NTAPI mvdm_host_oemuni_test_checked_free(PANSI_STRING string)
{
    if (string->Buffer == mvdm_host_oemuni_test_output) { ++mvdm_host_oemuni_test_borrowed_frees; return; }
    RtlFreeAnsiString(string);
}

/* Compile the actual original-owner function with only two failed conversion
 * endpoints and a checked free. None of these hooks enters the product. */
#define RtlAnsiStringToUnicodeString mvdm_host_oemuni_test_fail_ansi
#undef RtlUnicodeStringToOemString
#define RtlUnicodeStringToOemString mvdm_host_oemuni_test_fail_oem
#define RtlFreeAnsiString mvdm_host_oemuni_test_checked_free
#include "../../../src/mvdm-host/oemuni/process.c"

int main(void)
{
    DWORD result;
    for (mvdm_host_oemuni_test_fail_stage = 1; mvdm_host_oemuni_test_fail_stage <= 2; ++mvdm_host_oemuni_test_fail_stage) {
        memset(mvdm_host_oemuni_test_output, 0x5a, sizeof(mvdm_host_oemuni_test_output));
        mvdm_host_oemuni_test_borrowed_frees = 0;
        SetLastError(0);
        result = ExpandEnvironmentStringsOem("abc", mvdm_host_oemuni_test_output, sizeof(mvdm_host_oemuni_test_output));
        printf("S37_EXPAND_FAILURE stage=%d result=%lu error=%lu borrowed_frees=%d\n",
            mvdm_host_oemuni_test_fail_stage, result, GetLastError(), mvdm_host_oemuni_test_borrowed_frees);
        if (result || GetLastError() != ERROR_NOT_ENOUGH_MEMORY || mvdm_host_oemuni_test_borrowed_frees ||
            (unsigned char)mvdm_host_oemuni_test_output[sizeof(mvdm_host_oemuni_test_output)-1] != 0x5a) return mvdm_host_oemuni_test_fail_stage;
    }
    puts("S37_EXPAND_CONVERSION_FAILURE_ZERO_AND_SAFE_CLEANUP_OK");
    if (!SetEnvironmentVariableW(L"S37_ENV_FAILURE", L"abc")) return 3;
    for (mvdm_host_oemuni_test_fail_stage = 1; mvdm_host_oemuni_test_fail_stage <= 2; ++mvdm_host_oemuni_test_fail_stage) {
        memset(mvdm_host_oemuni_test_output, 0x5a, sizeof(mvdm_host_oemuni_test_output));
        mvdm_host_oemuni_test_oem_calls = 0;
        mvdm_host_oemuni_test_borrowed_frees = 0;
        SetLastError(0);
        result = GetEnvironmentVariableOem("S37_ENV_FAILURE", mvdm_host_oemuni_test_output, sizeof(mvdm_host_oemuni_test_output));
        printf("S37_ENV_FAILURE stage=%d result=%lu error=%lu oem_calls=%d\n",
            mvdm_host_oemuni_test_fail_stage, result, GetLastError(), mvdm_host_oemuni_test_oem_calls);
        if (result || GetLastError() != ERROR_NOT_ENOUGH_MEMORY || mvdm_host_oemuni_test_borrowed_frees ||
            mvdm_host_oemuni_test_oem_calls != mvdm_host_oemuni_test_fail_stage - 1 || mvdm_host_oemuni_test_output[0] != 0x5a) return 4;
    }
    if (!SetEnvironmentVariableW(L"S37_ENV_FAILURE", NULL)) return 5;
    puts("S37_ENV_CONVERSION_FAILURE_ORDER_OK");
    return 0;
}
