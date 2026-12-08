#include <windows.h>
#include <winternl.h>
#include <stdio.h>
#include <string.h>
#include "wow_user_registration_state.h"
/* Exact current diagnostic bodies, projected by the existing build helper.
 * No substitute registry/task implementation is used by this unit test. */
#include "wow-registration-trace.inc"

static int check(const char *label, const char *path)
{
    unsigned kind;
    int failures = 0;
    if (!SetEnvironmentVariableA("MVDM_WOW_REGISTRATION_TRACE_PATH", path))
        return 1;
    for (kind = 0; kind != 3; ++kind) {
        DWORD error;
        SetLastError(0x12345678);
        if (kind == 0) wow_user_registration_trace("sentinel", 17);
        else if (kind == 1) registration_trace_class("sentinel", 17);
        else registration_trace_context(NULL);
        error = GetLastError();
        printf("%s kind=%u error=%08lX\n", label, kind, error);
        failures += error != 0x12345678;
    }
    return failures;
}

int __cdecl main(int argc, char **argv)
{
    char too_long[MAX_PATH + 8];
    int failures;
    if (argc != 2) return 2;
    memset(too_long, 'x', sizeof(too_long) - 1);
    too_long[sizeof(too_long) - 1] = 0;
    failures = check("disabled", NULL);
    failures += check("invalid-path", "?:\\trace.txt");
    failures += check("oversized-path", too_long);
    failures += check("enabled", argv[1]);
    if (GetFileAttributesA(argv[1]) == INVALID_FILE_ATTRIBUTES) ++failures;
    SetEnvironmentVariableA("MVDM_WOW_REGISTRATION_TRACE_PATH", NULL);
    printf("WOW_REGISTRATION_TRACE_LAST_ERROR cases=12 failures=%d\n", failures);
    return failures ? 1 : 0;
}
