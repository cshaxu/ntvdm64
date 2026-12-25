#include <windows.h>
#include <winternl.h>
#include <stdio.h>
#include <string.h>

/* Exact current diagnostic bodies, projected by the existing build helper.
 * No substitute registry/task implementation is used by this unit test. */
#include "wow-registration-trace.inc"

static int compat_wow_test_check(const char *label, const char *path)
{
    const char *events[] = {"enter","failed","complete"};
    int failures = 0;
    if (!SetEnvironmentVariableA("MVDM_WOW_WINDOW_TRACE_PATH", path) && path) return 1;
    for(unsigned i=0; i<3; i++){
        SetLastError(0x3456+i);
        compat_wow_user_retirement_trace(events[i],17,i);
        if(GetLastError()!=0x3456+i){printf("failed %s %s\n",label,events[i]);++failures;}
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
    failures = compat_wow_test_check("disabled", NULL);
    failures += compat_wow_test_check("invalid-path", "?:\\trace.txt");
    failures += compat_wow_test_check("oversized-path", too_long);
    failures += compat_wow_test_check("enabled", argv[1]);
    {
        DWORD pid = GetCurrentProcessId();
        char expected[512], actual[512];
        DWORD tid = GetCurrentThreadId();
        int length = sprintf_s(expected, sizeof(expected),
            "%lu TaskRetirement tid=%lu task=00000011 stage=enter status=0\r\n"
            "%lu TaskRetirement tid=%lu task=00000011 stage=failed status=1\r\n"
            "%lu TaskRetirement tid=%lu task=00000011 stage=complete status=2\r\n",
            pid,tid,pid,tid,pid,tid);
        FILE *trace;
        if (fopen_s(&trace, argv[1], "rb")) return 1;
        if (fread(actual, 1, sizeof(actual), trace) != (size_t)length ||
                memcmp(actual, expected, (size_t)length)) ++failures;
        fclose(trace);
    }
    SetEnvironmentVariableA("MVDM_WOW_WINDOW_TRACE_PATH", NULL);
    printf("WOW_RETIREMENT_TRACE_LAST_ERROR cases=12 failures=%d\n", failures);
    return failures ? 1 : 0;
}
