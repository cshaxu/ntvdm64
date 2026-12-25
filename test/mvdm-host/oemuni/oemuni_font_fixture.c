#include <nt.h>
#include <ntrtl.h>
#include <nturtl.h>
#include <windows.h>
#include <oemuni.h>
#include <stdio.h>
#include <wchar.h>

static int mvdm_host_oemuni_test_calls, mvdm_host_oemuni_test_bad_name;
static BOOL mvdm_host_oemuni_test_provider_result;
static NTSTATUS mvdm_host_oemuni_test_conversion_failure;
static BOOL WINAPI mvdm_host_oemuni_test_font_provider(LPCWSTR name)
{
    ++mvdm_host_oemuni_test_calls;
    if (wcscmp(name, L"\x00e9.FON")) mvdm_host_oemuni_test_bad_name = 1;
    if (!mvdm_host_oemuni_test_provider_result) SetLastError(ERROR_FILE_NOT_FOUND);
    return mvdm_host_oemuni_test_provider_result;
}
static NTSTATUS NTAPI mvdm_host_oemuni_test_font_conversion(PUNICODE_STRING dst, PCOEM_STRING src, BOOLEAN allocate)
{
    if (mvdm_host_oemuni_test_conversion_failure) return mvdm_host_oemuni_test_conversion_failure;
    return RtlOemStringToUnicodeString(dst, src, allocate);
}

/* Compile the original owner. Only its external GDI call and injected
   conversion failures are substituted; no installed font is touched. */
#define RemoveFontResourceW mvdm_host_oemuni_test_font_provider
#define RtlOemStringToUnicodeString mvdm_host_oemuni_test_font_conversion
#include "../../../src/mvdm-host/oemuni/file.c"

int main(void)
{
    CHAR name[] = "\x82.FON";
    PWSTR original_buffer = NtCurrentTeb()->StaticUnicodeString.Buffer;
    USHORT original_capacity = NtCurrentTeb()->StaticUnicodeString.MaximumLength;
    if (GetOEMCP() != 437) return 1;
    mvdm_host_oemuni_test_provider_result = TRUE;
    if (!RemoveFontResourceOem(name) || mvdm_host_oemuni_test_calls != 1 || mvdm_host_oemuni_test_bad_name) return 2;
    mvdm_host_oemuni_test_provider_result = FALSE;
    if (RemoveFontResourceOem(name) || mvdm_host_oemuni_test_calls != 2 || GetLastError() != ERROR_FILE_NOT_FOUND) return 3;
    mvdm_host_oemuni_test_conversion_failure = STATUS_BUFFER_OVERFLOW;
    if (RemoveFontResourceOem(name) || mvdm_host_oemuni_test_calls != 2 || GetLastError() != ERROR_FILENAME_EXCED_RANGE) return 4;
    mvdm_host_oemuni_test_conversion_failure = STATUS_NO_MEMORY;
    if (RemoveFontResourceOem(name) || mvdm_host_oemuni_test_calls != 2 || GetLastError() != ERROR_NOT_ENOUGH_MEMORY) return 5;
    if (NtCurrentTeb()->StaticUnicodeString.Buffer != original_buffer ||
        NtCurrentTeb()->StaticUnicodeString.MaximumLength != original_capacity) return 6;
    mvdm_host_oemuni_test_conversion_failure = 0;
    mvdm_host_oemuni_test_provider_result = TRUE;
    if (!RemoveFontResourceOem(name) || mvdm_host_oemuni_test_calls != 3 || mvdm_host_oemuni_test_bad_name) return 7;
    puts("S37_FONT_ORIGINAL_OEM_CONVERSION_RESULT_FAILURE_TEB_REUSE_OK");
    return 0;
}
