/* Link the actual retained reporter; no guest execution or guest reads. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "compat/worker/mvdm_softpc_observation_interface.h"
int main(int argc, char **argv)
{
    char long_path[MAX_PATH + 32];
    const char *path;
    if (argc != 3) return 2;
    memset(long_path, 'x', sizeof(long_path) - 1);
    long_path[sizeof(long_path) - 1] = 0;
    path = !strcmp(argv[2], "disabled") ? NULL :
        (!strcmp(argv[2], "long") ? long_path : argv[1]);
    if (!SetEnvironmentVariableA("MVDM_S41_DPMI_MODE_REPORT_PATH", path) &&
        (path || GetLastError() != ERROR_ENVVAR_NOT_FOUND)) return 2;
    SetLastError(10004);
    compat_worker_report_dpmi_mode_state("fixture", 1, 2, 3, 4, 5, 6);
    if (GetLastError() != 10004) return 1;
    puts("OBSERVER_LAST_ERROR result=0");
    return 0;
}
