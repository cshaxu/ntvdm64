/* Project the reporter with its append-only sink in memory. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../support/unit/trace_sink.h"
static const char *compat_worker_test_path;
static DWORD compat_worker_test_read(const char *key,char *buffer,DWORD capacity)
{
    if(strcmp(key,"MVDM_S41_DPMI_MODE_REPORT_PATH")) abort();
    SetLastError(ERROR_ENVVAR_NOT_FOUND);
    if(!compat_worker_test_path)return 0;
    DWORD bytes=(DWORD)strlen(compat_worker_test_path)+1;
    if(bytes>capacity)return bytes;
    memcpy(buffer,compat_worker_test_path,bytes);
    return bytes-1;
}
#define GetEnvironmentVariableA compat_worker_test_read
#include "compat/worker/mvdm_softpc_observation.c"
#undef GetEnvironmentVariableA

static int compat_worker_test_check_mode(const char *trace, const char *mode)
{
    char long_path[MAX_PATH + 32];
    memset(long_path, 'x', sizeof(long_path) - 1);
    long_path[sizeof(long_path) - 1] = 0;
    compat_worker_test_path = !strcmp(mode, "disabled") ? NULL :
        (!strcmp(mode, "long") ? long_path : trace);
    compat_test_used=compat_test_opens=compat_test_closes=0;
    SetLastError(10004);
    compat_worker_report_dpmi_mode_state("fixture", 1, 2, 3, 4, 5, 6);
    if (GetLastError() != 10004) return 1;
    if (!strcmp(mode,"enabled")) {
        const char expected[]="fixture cr0=00000001 cr3=00000002 csip=0003:0004 dsbase=00000005 dslimit=00000006\r\n";
        if (compat_test_opens!=1 || compat_test_closes!=1 || compat_test_used!=sizeof(expected)-1 ||
            memcmp(compat_test_trace,expected,sizeof(expected)-1)) return 3;
    } else if (compat_test_used || compat_test_closes || compat_test_opens!=(DWORD)!strcmp(mode,"missing")) return 4;
    return 0;
}

int main(int argc, char **argv)
{
    LARGE_INTEGER frequency, start, stop;
    if (argc < 3 || !(argc & 1)) return 2;
    QueryPerformanceFrequency(&frequency);
    for (int i = 1; i < argc; i += 2) {
        QueryPerformanceCounter(&start);
        int result = compat_worker_test_check_mode(argv[i], argv[i + 1]);
        if (result) return result;
        QueryPerformanceCounter(&stop);
        if (argc == 3) puts("OBSERVER_LAST_ERROR result=0");
        else printf("OBSERVER_LAST_ERROR result=0 mode=%s us=%lld\n", argv[i + 1],
            (stop.QuadPart - start.QuadPart) * 1000000 / frequency.QuadPart);
    }
    return 0;
}
