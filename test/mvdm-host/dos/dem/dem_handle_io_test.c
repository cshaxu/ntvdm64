/* Selected DEM handlers with a discontinuous guest buffer and synchronous I/O substitutes. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "compat/include/guest_location.h"
#include "compat/include/guest_memory_lease.h"
#include "compat/include/host_context.h"

enum { MVDM_HOST_DEM_TEST_NORMAL, MVDM_HOST_DEM_TEST_SHORT_IO, MVDM_HOST_DEM_TEST_FAILED_SEEK, MVDM_HOST_DEM_TEST_FAILED_IO, MVDM_HOST_DEM_TEST_BROKEN, MVDM_HOST_DEM_TEST_FULL, MVDM_HOST_DEM_TEST_PIPE_OK, MVDM_HOST_DEM_TEST_PIPE_FAIL,
       MVDM_HOST_DEM_TEST_MORE, MVDM_HOST_DEM_TEST_TRUNCATE_OK, MVDM_HOST_DEM_TEST_TRUNCATE_FAIL, MVDM_HOST_DEM_TEST_DENIED, MVDM_HOST_DEM_TEST_FAILED_COMMIT, MVDM_HOST_DEM_TEST_EMPTY_PIPE };
static unsigned mvdm_host_dem_test_scenario, mvdm_host_dem_test_ax, mvdm_host_dem_test_carry, mvdm_host_dem_test_errors, mvdm_host_dem_test_writes, mvdm_host_dem_test_truncates, mvdm_host_dem_test_io, mvdm_host_dem_test_count;
static BYTE mvdm_host_dem_test_memory[8], mvdm_host_dem_test_sent[4];
static struct { WORD ExtendedError; BYTE ExtendedErrorLocus, ExtendedErrorAction, ExtendedErrorClass; } mvdm_host_dem_test_packet;
#define pExtendedError (&mvdm_host_dem_test_packet)
#define errLOC_Net 2
#define errCLASS_TempSit 3
#define errACT_Retry 4
#define STOREWORD(dest,v) ((dest)=(v))
#define GETHANDLE(a,b) ((HANDLE)1)
#define getDS() 0x100
#define getDX() 0xffe
#define getCX() mvdm_host_dem_test_count
#define getSI() 0
#define getBX() 0
#define getZF() (mvdm_host_dem_test_scenario!=MVDM_HOST_DEM_TEST_FAILED_SEEK)
#define setCF(c) (mvdm_host_dem_test_carry=(c))
#define setAX(v) (mvdm_host_dem_test_ax=(v))
#define IsVdmRedirLoaded() (mvdm_host_dem_test_scenario==MVDM_HOST_DEM_TEST_PIPE_OK || mvdm_host_dem_test_scenario==MVDM_HOST_DEM_TEST_PIPE_FAIL || mvdm_host_dem_test_scenario==MVDM_HOST_DEM_TEST_MORE || mvdm_host_dem_test_scenario==MVDM_HOST_DEM_TEST_EMPTY_PIPE)
#define VrIsNamedPipeHandle(h) TRUE
#define SetFilePointer(h,l,z,w) (SetLastError(ERROR_SEEK),INVALID_SET_FILE_POINTER)
#define SetEndOfFile(h) (++mvdm_host_dem_test_truncates,SetLastError(ERROR_WRITE_FAULT),mvdm_host_dem_test_scenario!=MVDM_HOST_DEM_TEST_TRUNCATE_FAIL)
#define demClientError(h,d) (mvdm_host_dem_test_ax=GetLastError(),mvdm_host_dem_test_carry=1)
static guest_memory_lease_context mvdm_host_dem_test_leases;
static compat_host_context mvdm_host_dem_test_context;
/* A transfer across 0x1fff maps to two separated byte pairs. */
int ccpu_guest_memory_transfer(uint32_t a, uint8_t *bytes, uint32_t n, int write)
{
    if (a!=0x1ffe || n!=4 || compat_host_context_current()!=&mvdm_host_dem_test_context ||
            mvdm_host_dem_test_context.guest_memory!=&mvdm_host_dem_test_leases || (write && mvdm_host_dem_test_writes)) { ++mvdm_host_dem_test_errors; return 0; }
    if (write) {
        if (mvdm_host_dem_test_scenario==MVDM_HOST_DEM_TEST_FAILED_COMMIT) return 0;
        memcpy(mvdm_host_dem_test_memory,bytes,2);
        memcpy(mvdm_host_dem_test_memory+6,bytes+2,2);
    } else {
        if (mvdm_host_dem_test_scenario==MVDM_HOST_DEM_TEST_DENIED) return 0;
        memcpy(bytes,mvdm_host_dem_test_memory,2);
        memcpy(bytes+2,mvdm_host_dem_test_memory+6,2);
    }
    return 1;
}

static BOOL mvdm_host_dem_test_transfer(void *buffer, DWORD n, DWORD *done, DWORD *pipe_error)
{
    DWORD e=0;
    ++mvdm_host_dem_test_io;
    if (!buffer || n!=mvdm_host_dem_test_count) { ++mvdm_host_dem_test_errors; return FALSE; }
    if (mvdm_host_dem_test_scenario==MVDM_HOST_DEM_TEST_FAILED_IO || mvdm_host_dem_test_scenario==MVDM_HOST_DEM_TEST_PIPE_FAIL) e=ERROR_ACCESS_DENIED;
    if (mvdm_host_dem_test_scenario==MVDM_HOST_DEM_TEST_BROKEN) e=ERROR_BROKEN_PIPE;
    if (mvdm_host_dem_test_scenario==MVDM_HOST_DEM_TEST_FULL) e=ERROR_DISK_FULL;
    if (mvdm_host_dem_test_scenario==MVDM_HOST_DEM_TEST_MORE) e=ERROR_MORE_DATA;
    if (pipe_error) *pipe_error=e;
    SetLastError(e);
    if (e && e!=ERROR_MORE_DATA) return FALSE;
    *done=mvdm_host_dem_test_scenario==MVDM_HOST_DEM_TEST_SHORT_IO || mvdm_host_dem_test_scenario==MVDM_HOST_DEM_TEST_MORE ? 1 : n;
    if (mvdm_host_dem_test_writes) memcpy(mvdm_host_dem_test_sent,buffer,*done);
    else memcpy(buffer,"ABCD",*done);
    return TRUE;
}
#define VrReadNamedPipe(h,b,n,d,e) mvdm_host_dem_test_transfer(b,n,d,e)
#define VrWriteNamedPipe(h,b,n,d) mvdm_host_dem_test_transfer(b,n,d,NULL)
#define ReadFile(h,b,n,d,o) mvdm_host_dem_test_transfer(b,n,d,NULL)
#define WriteFile(h,b,n,d,o) mvdm_host_dem_test_transfer(b,n,d,NULL)
#include "dem-handle-io.inc"

static int mvdm_host_dem_test_check_io(unsigned write, unsigned what, unsigned cf, unsigned result)
{
    mvdm_host_dem_test_scenario=what; mvdm_host_dem_test_writes=write; mvdm_host_dem_test_ax=99; mvdm_host_dem_test_carry=2;
    mvdm_host_dem_test_count=(what==MVDM_HOST_DEM_TEST_TRUNCATE_OK || what==MVDM_HOST_DEM_TEST_TRUNCATE_FAIL || what==MVDM_HOST_DEM_TEST_EMPTY_PIPE) ? 0 : 4;
    mvdm_host_dem_test_io=mvdm_host_dem_test_truncates=mvdm_host_dem_test_errors=0;
    memcpy(mvdm_host_dem_test_memory,"12....34",8);
    memset(mvdm_host_dem_test_sent,0,sizeof(mvdm_host_dem_test_sent));
    memset(&mvdm_host_dem_test_packet,0,sizeof(mvdm_host_dem_test_packet));
    if (write) demWrite(); else demRead();
    for (unsigned i=0;i<COMPAT_GUEST_MEMORY_LEASE_MAXIMUM;i++)
        if (mvdm_host_dem_test_leases.leases[i].epoch) return 1;
    if (mvdm_host_dem_test_errors || mvdm_host_dem_test_carry!=cf || mvdm_host_dem_test_ax!=result ||
        mvdm_host_dem_test_truncates!=(what==MVDM_HOST_DEM_TEST_TRUNCATE_OK || what==MVDM_HOST_DEM_TEST_TRUNCATE_FAIL) ||
        mvdm_host_dem_test_io!=(what!=MVDM_HOST_DEM_TEST_FAILED_SEEK && what!=MVDM_HOST_DEM_TEST_TRUNCATE_OK && what!=MVDM_HOST_DEM_TEST_TRUNCATE_FAIL && what!=MVDM_HOST_DEM_TEST_DENIED))
        return 1;
    if (what==MVDM_HOST_DEM_TEST_MORE && (mvdm_host_dem_test_packet.ExtendedError!=ERROR_MORE_DATA || mvdm_host_dem_test_packet.ExtendedErrorAction!=errACT_Retry)) return 1;
    if (write && !cf && mvdm_host_dem_test_count && result && memcmp(mvdm_host_dem_test_sent,"1234",result)) return 1;
    return memcmp(mvdm_host_dem_test_memory,write || cf || !result ? "12....34" : result==1 ? "A2....34" : "AB....CD",8)!=0;
}
static unsigned mvdm_host_dem_test_run(void)
{
    unsigned w, bad=0;
    for (w=0;w<2;++w) {
        bad+=mvdm_host_dem_test_check_io(w,MVDM_HOST_DEM_TEST_NORMAL,0,4);
        bad+=mvdm_host_dem_test_check_io(w,MVDM_HOST_DEM_TEST_SHORT_IO,0,1);
        bad+=mvdm_host_dem_test_check_io(w,MVDM_HOST_DEM_TEST_FAILED_SEEK,1,ERROR_SEEK);
        bad+=mvdm_host_dem_test_check_io(w,MVDM_HOST_DEM_TEST_FAILED_IO,1,ERROR_ACCESS_DENIED);
        bad+=mvdm_host_dem_test_check_io(w,MVDM_HOST_DEM_TEST_PIPE_OK,0,4);
        bad+=mvdm_host_dem_test_check_io(w,MVDM_HOST_DEM_TEST_PIPE_FAIL,1,ERROR_ACCESS_DENIED);
        bad+=mvdm_host_dem_test_check_io(w,MVDM_HOST_DEM_TEST_DENIED,1,ERROR_INVALID_ADDRESS);
        bad+=mvdm_host_dem_test_check_io(w,MVDM_HOST_DEM_TEST_EMPTY_PIPE,0,0);
    }
    bad+=mvdm_host_dem_test_check_io(0,MVDM_HOST_DEM_TEST_BROKEN,0,0);
    bad+=mvdm_host_dem_test_check_io(0,MVDM_HOST_DEM_TEST_MORE,0,1);
    bad+=mvdm_host_dem_test_check_io(0,MVDM_HOST_DEM_TEST_FAILED_COMMIT,1,ERROR_INVALID_ADDRESS);
    bad+=mvdm_host_dem_test_check_io(1,MVDM_HOST_DEM_TEST_FULL,0,0);
    bad+=mvdm_host_dem_test_check_io(1,MVDM_HOST_DEM_TEST_TRUNCATE_OK,0,99);
    bad+=mvdm_host_dem_test_check_io(1,MVDM_HOST_DEM_TEST_TRUNCATE_FAIL,1,ERROR_WRITE_FAULT);
    return bad;
}

int main(void)
{
    mvdm_host_dem_test_context.state=COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
    mvdm_host_dem_test_context.guest_memory=&mvdm_host_dem_test_leases;
    if (!compat_guest_memory_lease_begin(&mvdm_host_dem_test_leases) || !COMPAT_WORKER_HOST_CONTEXT_BIND(&mvdm_host_dem_test_context)) return 1;
    unsigned bad=mvdm_host_dem_test_run();
    if (!COMPAT_WORKER_HOST_CONTEXT_UNBIND(&mvdm_host_dem_test_context)) return 2;
    compat_guest_memory_lease_end(&mvdm_host_dem_test_leases);
    compat_worker_host_context_dispose(&mvdm_host_dem_test_context);
    printf("DEM_HANDLE_IO cases=22 failures=%u\n",bad);
    return bad!=0;
}
