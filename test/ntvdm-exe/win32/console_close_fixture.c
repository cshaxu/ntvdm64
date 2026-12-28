/* Keep the worker's real close path. Only the deliberately hung callback
 * uses a shorter clock after proving the requested production deadline. */
#include "ntvdm-exe/win32/worker_lifecycle.h"
#include <stdio.h>

extern BOOL ntvdm_exe_test_hung_callback(void);
static DWORD ntvdm_exe_test_join(HANDLE thread,DWORD timeout);
#define WaitForSingleObject ntvdm_exe_test_join
#include "ntvdm-exe/win32/worker_lifecycle.c"
#undef WaitForSingleObject

static DWORD ntvdm_exe_test_join(HANDLE thread,DWORD timeout)
{
    if(!ntvdm_exe_test_hung_callback())return WaitForSingleObject(thread,timeout);
    if(timeout!=5000 || timeout!=COMMON_PROTOCOL_LIFECYCLE_GRACE_MS)
        ExitProcess(ERROR_INVALID_PARAMETER);
    DWORD result=WaitForSingleObject(thread,500);
    if(result!=WAIT_TIMEOUT || GetThreadId(thread)!=(DWORD)ntvdm_exe_lifecycle.exit_owner)
        ExitProcess(ERROR_INVALID_STATE);
    puts("PASS close join timed out");
    fflush(stdout);
    return result;
}
