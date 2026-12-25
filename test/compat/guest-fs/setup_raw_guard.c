#define compat_fs_GetBinaryTypeA setup_original_binary
/* Test-only second guard: deny every raw drive, including unmapped ones. */
#define compat_guest_fs_raw_disk_allowed setup_original_raw_allowed
#include "../../../src/compat/guest-fs/guest_fs.c"
#undef compat_guest_fs_raw_disk_allowed
#undef compat_fs_GetBinaryTypeA
#include "../../integration/observation/setup_disk_trace.h"
BOOL compat_guest_fs_raw_disk_allowed(unsigned drive)
{
    BOOL allowed=setup_original_raw_allowed(drive);
    setup_record("raw-policy drive=%u original=%d diagnostic=deny",drive,allowed);
    if(allowed)SetLastError(ERROR_ACCESS_DENIED);
    return FALSE;
}

BOOL WINAPI compat_fs_GetBinaryTypeA(PCSTR input,LPDWORD type)
{
    BOOL result=setup_original_binary(input,type);
    setup_record("binary path=%s result=%d type=%lu error=%lu",input,result,result?*type:999,GetLastError());
    return result;
}
