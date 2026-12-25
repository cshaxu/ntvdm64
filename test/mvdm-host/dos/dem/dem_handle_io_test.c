/* Selected DEM handlers with a discontinuous guest buffer and synchronous I/O substitutes. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "compat/include/guest_location.h"
#include "compat/include/guest_memory_lease.h"
#include "compat/include/host_context.h"

enum { normal, short_io, failed_seek, failed_io, broken, full, pipe_ok, pipe_fail,
       more, truncate_ok, truncate_fail, denied, failed_commit, empty_pipe };
static unsigned scenario, ax, carry, errors, writes, truncates, io, count;
static BYTE memory[8], sent[4];
static struct { WORD ExtendedError; BYTE ExtendedErrorLocus, ExtendedErrorAction, ExtendedErrorClass; } packet;
#define pExtendedError (&packet)
#define errLOC_Net 2
#define errCLASS_TempSit 3
#define errACT_Retry 4
#define STOREWORD(dest,v) ((dest)=(v))
#define GETHANDLE(a,b) ((HANDLE)1)
#define getDS() 0x100
#define getDX() 0xffe
#define getCX() count
#define getSI() 0
#define getBX() 0
#define getZF() (scenario!=failed_seek)
#define setCF(c) (carry=(c))
#define setAX(v) (ax=(v))
#define IsVdmRedirLoaded() (scenario==pipe_ok || scenario==pipe_fail || scenario==more || scenario==empty_pipe)
#define VrIsNamedPipeHandle(h) TRUE
#define SetFilePointer(h,l,z,w) (SetLastError(ERROR_SEEK),INVALID_SET_FILE_POINTER)
#define SetEndOfFile(h) (++truncates,SetLastError(ERROR_WRITE_FAULT),scenario!=truncate_fail)
#define demClientError(h,d) (ax=GetLastError(),carry=1)
static guest_memory_lease_context leases;
static compat_host_context context;
/* A transfer across 0x1fff maps to two separated byte pairs. */
int ccpu_guest_memory_transfer(uint32_t a, uint8_t *bytes, uint32_t n, int write)
{
    if (a!=0x1ffe || n!=4 || compat_host_context_current()!=&context ||
            context.guest_memory!=&leases || (write && writes)) { ++errors; return 0; }
    if (write) {
        if (scenario==failed_commit) return 0;
        memcpy(memory,bytes,2);
        memcpy(memory+6,bytes+2,2);
    } else {
        if (scenario==denied) return 0;
        memcpy(bytes,memory,2);
        memcpy(bytes+2,memory+6,2);
    }
    return 1;
}

static BOOL transfer(void *buffer, DWORD n, DWORD *done, DWORD *pipe_error)
{
    DWORD e=0;
    ++io;
    if (!buffer || n!=count) { ++errors; return FALSE; }
    if (scenario==failed_io || scenario==pipe_fail) e=ERROR_ACCESS_DENIED;
    if (scenario==broken) e=ERROR_BROKEN_PIPE;
    if (scenario==full) e=ERROR_DISK_FULL;
    if (scenario==more) e=ERROR_MORE_DATA;
    if (pipe_error) *pipe_error=e;
    SetLastError(e);
    if (e && e!=ERROR_MORE_DATA) return FALSE;
    *done=scenario==short_io || scenario==more ? 1 : n;
    if (writes) memcpy(sent,buffer,*done);
    else memcpy(buffer,"ABCD",*done);
    return TRUE;
}
#define VrReadNamedPipe(h,b,n,d,e) transfer(b,n,d,e)
#define VrWriteNamedPipe(h,b,n,d) transfer(b,n,d,NULL)
#define ReadFile(h,b,n,d,o) transfer(b,n,d,NULL)
#define WriteFile(h,b,n,d,o) transfer(b,n,d,NULL)
#include "dem-handle-io.inc"

static int check_io(unsigned write, unsigned what, unsigned cf, unsigned result)
{
    scenario=what; writes=write; ax=99; carry=2;
    count=(what==truncate_ok || what==truncate_fail || what==empty_pipe) ? 0 : 4;
    io=truncates=errors=0;
    memcpy(memory,"12....34",8);
    memset(sent,0,sizeof(sent));
    memset(&packet,0,sizeof(packet));
    if (write) demWrite(); else demRead();
    for (unsigned i=0;i<COMPAT_GUEST_MEMORY_LEASE_MAXIMUM;i++)
        if (leases.leases[i].epoch) return 1;
    if (errors || carry!=cf || ax!=result ||
        truncates!=(what==truncate_ok || what==truncate_fail) ||
        io!=(what!=failed_seek && what!=truncate_ok && what!=truncate_fail && what!=denied))
        return 1;
    if (what==more && (packet.ExtendedError!=ERROR_MORE_DATA || packet.ExtendedErrorAction!=errACT_Retry)) return 1;
    if (write && !cf && count && result && memcmp(sent,"1234",result)) return 1;
    return memcmp(memory,write || cf || !result ? "12....34" : result==1 ? "A2....34" : "AB....CD",8)!=0;
}
static unsigned run(void)
{
    unsigned w, bad=0;
    for (w=0;w<2;++w) {
        bad+=check_io(w,normal,0,4);
        bad+=check_io(w,short_io,0,1);
        bad+=check_io(w,failed_seek,1,ERROR_SEEK);
        bad+=check_io(w,failed_io,1,ERROR_ACCESS_DENIED);
        bad+=check_io(w,pipe_ok,0,4);
        bad+=check_io(w,pipe_fail,1,ERROR_ACCESS_DENIED);
        bad+=check_io(w,denied,1,ERROR_INVALID_ADDRESS);
        bad+=check_io(w,empty_pipe,0,0);
    }
    bad+=check_io(0,broken,0,0);
    bad+=check_io(0,more,0,1);
    bad+=check_io(0,failed_commit,1,ERROR_INVALID_ADDRESS);
    bad+=check_io(1,full,0,0);
    bad+=check_io(1,truncate_ok,0,99);
    bad+=check_io(1,truncate_fail,1,ERROR_WRITE_FAULT);
    return bad;
}

int main(void)
{
    context.state=COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
    context.guest_memory=&leases;
    if (!compat_guest_memory_lease_begin(&leases) || !COMPAT_WORKER_HOST_CONTEXT_BIND(&context)) return 1;
    unsigned bad=run();
    if (!COMPAT_WORKER_HOST_CONTEXT_UNBIND(&context)) return 2;
    compat_guest_memory_lease_end(&leases);
    compat_worker_host_context_dispose(&context);
    printf("DEM_HANDLE_IO cases=22 failures=%u\n",bad);
    return bad!=0;
}
