/* Exercise the projected filename selector with a controlled provider. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef char *PSZ;
static int mvdm_host_wow32_test_calls, mvdm_host_wow32_test_available;
static int mvdm_softpc_profile_shadow_system_ini(char *out, uint32_t capacity)
{
    ++mvdm_host_wow32_test_calls;
    if (capacity != MAX_PATH) return 0;
    out[0] = 0;
    if (!mvdm_host_wow32_test_available) return 0;
    strcpy(out, "nvm0123.tmp");
    return 1;
}
#include THUNK_SOURCE
int main(void)
{
    char path[MAX_PATH], name[] = "SyStEm.InI", other[] = ".\\system.ini";
    if (W32PrivateProfileFileName(NULL, path) ||
        W32PrivateProfileFileName(other, path) != other || mvdm_host_wow32_test_calls) return 1;
    if (W32PrivateProfileFileName(name, path) != name || mvdm_host_wow32_test_calls != 1) return 2;
    mvdm_host_wow32_test_available = 1;
    if (W32PrivateProfileFileName(name, path) != path ||
        strcmp(path, "nvm0123.tmp") || strcmp(name, "SyStEm.InI") || mvdm_host_wow32_test_calls != 2) return 3;
    puts("WOW_PROFILE_SELECTION null=1 qualified=1 fallback=1 shadow=1");
    return 0;
}
