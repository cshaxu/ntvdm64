/* Test-only second guard: deny every raw drive, including valid letters. */
#define compat_guest_fs_raw_disk_allowed setup_original_raw_allowed
#include "../../../src/compat/guest-fs/guest_fs.c"
#undef compat_guest_fs_raw_disk_allowed
#include "setup_disk_trace.h"
BOOL compat_guest_fs_raw_disk_allowed(unsigned drive)
{
    BOOL allowed=setup_original_raw_allowed(drive);
    setup_record("raw-policy drive=%u original=%d diagnostic=deny",drive,allowed);
    if(allowed)SetLastError(ERROR_ACCESS_DENIED);
    return FALSE;
}
