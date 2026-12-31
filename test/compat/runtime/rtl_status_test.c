#include "compat/runtime/thread_context_interface.h"

static guest_teb_view compat_runtime_test_teb;
static NTSTATUS compat_runtime_test_delegated;

compat_runtime_support_teb_ptr NTAPI compat_runtime_current_teb(void)
{
    return &compat_runtime_test_teb;
}

/* The C1 fixture checks the real ntdll ABI. Here we observe delegation
 * even when the host would return the same value as the XP override. */
#undef NTSYSAPI
#define NTSYSAPI
#define RtlNtStatusToDosErrorNoTeb compat_runtime_test_fallback
#define RtlNtStatusToDosError compat_runtime_test_convert
#include "compat/runtime/rtl_status.c"

ULONG NTAPI compat_runtime_test_fallback(NTSTATUS input)
{
    compat_runtime_test_delegated = input;
    return ERROR_NOT_FOUND;
}

int main(void)
{
    static const struct { ULONG input, error; } cases[] = {
        { 0xC000000E, ERROR_FILE_NOT_FOUND }, { 0xD000000E, ERROR_FILE_NOT_FOUND },
        { 0xC000022A, 0xC000022A }, { 0xD000022A, 0xC000022A },
        { 0xC000022B, 0xC000022B }, { 0xD000022B, 0xC000022B },
        { 0xC0000253, ERROR_INTERNAL_ERROR }, { 0xD0000253, ERROR_INTERNAL_ERROR }
    };
    compat_runtime_test_teb.LastErrorValue = 0x12345678;
    for (unsigned i = 0; i < ARRAYSIZE(cases); ++i) {
        NTSTATUS input = (NTSTATUS)cases[i].input;
        if (compat_runtime_test_convert(input) != cases[i].error ||
            compat_runtime_test_teb.LastStatusValue != input ||
            compat_runtime_test_teb.LastErrorValue != 0x12345678 ||
            compat_runtime_test_delegated) return (int)i + 1;
    }
    NTSTATUS other = (NTSTATUS)0xD0000225;
    return compat_runtime_test_convert(other) != ERROR_NOT_FOUND ||
        compat_runtime_test_delegated != other || compat_runtime_test_teb.LastStatusValue != other ||
        compat_runtime_test_teb.LastErrorValue != 0x12345678;
}
