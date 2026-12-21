/* Current product Get functions with controlled admission/transport failures.
 * Native handles, receipt take, wire preparation and cleanup are real. */
#include <service_internal.h>
#include <rpc.h>
#include <rpcasync.h>
#include <service.h>
#include "lib-win32/handle/duplicate.h"
#include "ntsrv-exe/transport/rpc_security.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
static HANDLE sources[3],wait_source;
static unsigned closed[3],allocations,duplicates,fail_alloc,fail_dup;
static DWORD rpc_error;
static broker_rpc_scope scope;
static BOOL WINAPI tracked_close(HANDLE handle)
{
    for(unsigned i=0;i<3;++i)if(sources[i]==handle) {
        assert(!closed[i]);++closed[i];
    }
    return CloseHandle(handle);
}
static void *test_allocate(size_t bytes)
{ return ++allocations==fail_alloc ? NULL : malloc(bytes); }
static void test_free(void *value){free(value);}
static DWORD test_duplicate(HANDLE from,HANDLE handle,HANDLE to,HANDLE *result)
{
    if(++duplicates==fail_dup)return ERROR_ACCESS_DENIED;
    return win32_handle_duplicate(from,handle,to,result);
}
static error_status_t basesrv_complete_rpc(PRPC_ASYNC_STATE async,DWORD error)
{ (void)async;rpc_error=error;return ERROR_SUCCESS; }
static DWORD test_peer(const broker_rpc_scope *s,handle_t binding,HANDLE process,DWORD *pid)
{ (void)s;(void)binding;(void)process;*pid=GetCurrentProcessId();return 0; }
static DWORD export_get(OPENNT_BASE_CONNECTION *c,DWORD pid,DWORD gen,VDM_GET *input,
    VDM_GET_RESULT *output,HANDLE *wait,HANDLE standard[3],ULONG *count)
{
    (void)c;(void)pid;(void)gen;(void)input;
    output->fields[0].data=test_allocate(4);
    if (!output->fields[0].data) return ERROR_NOT_ENOUGH_MEMORY;
    output->fields[0].size=4;
    *wait=wait_source;*count=3;
    memcpy(standard,sources,sizeof(sources));return 0;
}
#define CloseHandle tracked_close
#define MIDL_user_allocate test_allocate
#define MIDL_user_free test_free
#define win32_handle_duplicate test_duplicate
#define broker_rpc_peer_process test_peer
#define OpenNtBaseServiceGet export_get
#include "export.inc"
#include "rpc.inc"
#undef OpenNtBaseServiceGet
#undef broker_rpc_peer_process
#undef win32_handle_duplicate
#undef MIDL_user_free
#undef MIDL_user_allocate
#undef CloseHandle

static uint32_t stream_receipt;
static unsigned dispatched,wait_resolved;
static NTSTATUS test_dispatch(PCSR_API_MSG input,uint32_t operation,ULONG bytes)
{
    BASE_API_MSG *message=(BASE_API_MSG *)input;(void)operation;(void)bytes;
    ++dispatched;
    message->u.GetNextVDMCommand.StdIn=(HANDLE)(ULONG_PTR)stream_receipt;
    message->u.GetNextVDMCommand.StdOut=message->u.GetNextVDMCommand.StdIn;
    message->u.GetNextVDMCommand.StdErr=message->u.GetNextVDMCommand.StdIn;
    return STATUS_SUCCESS;
}
static DWORD service_wait_resolve(OPENNT_BASE_CONNECTION *c,DWORD gen,HANDLE receipt,DWORD role,HANDLE *event)
{ (void)c;(void)gen;(void)receipt;(void)role;(void)event;++wait_resolved;return ERROR_INVALID_HANDLE; }
#define OpenNtBaseServiceGet actual_service_get
#define OpenNtBaseDispatchOperation test_dispatch
#define CloseHandle tracked_close
#include "dispatch.inc"
#include "service.inc"
#undef CloseHandle
#undef OpenNtBaseDispatchOperation
#undef OpenNtBaseServiceGet

static void export_cases(void)
{
    for(unsigned alias=0;alias<2;++alias)for(unsigned failure=0;failure<9;++failure) {
        HANDLE reader=NULL,file=NULL,*waits=NULL,*pipes=NULL,*files=NULL;
        ULONG wc=0,pc=0,fc=0,pm=0,fm=0;VDM_GET_RESULT reply={0};VDM_GET input={0};
        DWORD got;char byte;
        assert(CreatePipe(&reader,&sources[0],NULL,0));
        file=CreateFileW(L"NUL",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        assert(file!=INVALID_HANDLE_VALUE);
        sources[1]=sources[0];sources[2]=alias ? sources[0] : file;
        wait_source=CreateEventW(NULL,TRUE,FALSE,NULL);assert(wait_source);
        ZeroMemory(closed,sizeof(closed));allocations=duplicates=0;
        fail_alloc=failure<=4 ? failure : 0;fail_dup=failure>4 ? failure-4 : 0;
        assert(!Server_Get(NULL,NULL,NULL,NULL,1,&input,&wc,&waits,&pm,&pc,&pipes,&fm,&fc,&files,&reply));
        assert(rpc_error==(DWORD)(fail_alloc && allocations>=fail_alloc ? ERROR_NOT_ENOUGH_MEMORY :
            fail_dup && duplicates>=fail_dup ? ERROR_ACCESS_DENIED : ERROR_SUCCESS));
        if (fail_alloc==1) {
            /* No typed reply was prepared, so the fixture still owns the sources. */
            assert(!closed[0] && !closed[1] && !closed[2]);
            CloseHandle(sources[0]);
            if (!alias) CloseHandle(file);
        } else assert(closed[0]==1 && closed[1]==1 && closed[2]==1);
        if(rpc_error)assert(!wc && !waits && !pm && !pc && !pipes && !fm && !fc && !files &&
            !reply.fields[0].size && !reply.fields[0].data);
        else {
            assert(reply.fields[0].size==4 && reply.fields[0].data && wc==1 &&
                pc+fc==3 && pm==(alias ? 7u : 3u) && fm==(alias ? 0u : 4u));
            OpenNtBaseReleaseGetCommand(&reply);
        }
        if(waits){CloseHandle(*waits);free(waits);}
        if(pipes){for(ULONG i=0;i<pc;++i)CloseHandle(pipes[i]);free(pipes);}
        if(files){for(ULONG i=0;i<fc;++i)CloseHandle(files[i]);free(files);}
        assert(!ReadFile(reader,&byte,1,&got,NULL) && GetLastError()==ERROR_BROKEN_PIPE);
        CloseHandle(reader);CloseHandle(wait_source);if(alias)CloseHandle(file);
    }
}
static void service_failure(void)
{
    OPENNT_BASE_SERVICE *owner=OpenNtBaseServiceStart();OPENNT_BASE_CONNECTION *connection=NULL;
    HANDLE self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,GetCurrentProcessId());
    DWORD generation=0;ULONG count=0;
    VDM_GET request={0};VDM_GET_RESULT reply={0};
    HANDLE standard[3],wait=NULL,reader=NULL;
    assert(owner && self && !OpenNtBaseServiceConnect(owner,self,&connection,&generation));
    /* No live launch reservation: exercise the existing-worker receipt route. */
    connection->reservation=1;
    connection->console=CreateEventW(NULL,TRUE,FALSE,NULL);assert(connection->console);
    assert(CreatePipe(&reader,&sources[0],NULL,0));sources[1]=sources[2]=sources[0];
    ZeroMemory(closed,sizeof(closed));
    assert(!broker_vdm_receipt_accept(&connection->streams,BROKER_VDM_STDIN,sources[0],&stream_receipt));
    CloseHandle(sources[0]);
    assert(!broker_vdm_receipt_resolve(&connection->streams,generation,stream_receipt,BROKER_VDM_STDIN,&sources[0]));
    sources[1]=sources[2]=sources[0];
    request.state=ASKING_FOR_ENVIRONMENT;
    request.present=1;
    request.capacity[0]=4;
    assert(actual_service_get(connection,GetCurrentProcessId(),generation,&request,&reply,
        &wait,standard,&count)==ERROR_INVALID_HANDLE);
    assert(!reply.fields[0].data && !count && !standard[0] && !standard[1] && !standard[2]);
    assert(dispatched==1 && wait_resolved==1);
    assert(closed[0]==1 && closed[1]==1 && closed[2]==1);
    {DWORD got;char byte;assert(!ReadFile(reader,&byte,1,&got,NULL) && GetLastError()==ERROR_BROKEN_PIPE);}
    CloseHandle(reader);CloseHandle(connection->console);connection->console=NULL;
    assert(!OpenNtBaseServiceDisconnect(connection));CloseHandle(self);assert(OpenNtBaseServiceStop(owner));
}
int main(void)
{
    export_cases();service_failure();
    puts("GET-CLEANUP-PASS export-cases=18 service-alias=1 pipe-eof=19");return 0;
}
