/* Current product Get functions with controlled admission/transport failures.
 * Native handles, receipt take, wire preparation and cleanup are real. */
#include <service_internal.h>
#include <rpc.h>
#include <rpcasync.h>
#include <service.h>
#include "lib-win32/handle/duplicate_interface.h"
#include "ntsrv-exe/transport/rpc_security.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
static HANDLE sources[3],wait_source;
static unsigned closed[3],allocations,duplicates,fail_alloc,fail_dup;
static DWORD rpc_error;
static BOOL WINAPI tracked_close(HANDLE handle)
{
    for(unsigned i=0;i<3;++i)if(sources[i]==handle) {
        assert(!closed[i]);++closed[i];
    }
    return CloseHandle(handle);
}
static void *test_allocate(size_t bytes)
{ return ++allocations==fail_alloc ? NULL : malloc(bytes); }
static DWORD test_duplicate(HANDLE from,HANDLE handle,HANDLE to,HANDLE *result)
{
    if(++duplicates==fail_dup)return ERROR_ACCESS_DENIED;
    return lib_win32_handle_duplicate(from,handle,to,result);
}
static RPC_STATUS RPC_ENTRY complete_call(PRPC_ASYNC_STATE async,void *reply)
{ (void)async;rpc_error=*(DWORD *)reply;return RPC_S_OK; }
static DWORD test_peer(const common_base_srv_broker_rpc_scope *s,handle_t binding,HANDLE process,DWORD *pid)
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
#define lib_win32_handle_duplicate test_duplicate
#define broker_rpc_peer_process test_peer
#define OpenNtBaseServiceGet export_get
#define main server_main
#define RpcAsyncCompleteCall complete_call
#include "ntsrv-exe/main.c"
#undef RpcAsyncCompleteCall
#undef main
#undef OpenNtBaseServiceGet
#undef broker_rpc_peer_process
#undef lib_win32_handle_duplicate
#undef CloseHandle

static uint32_t stream_receipt;
static unsigned dispatched,wait_resolved;
static NTSTATUS test_get(PCSR_API_MSG input,CSR_REPLY_STATUS *reply)
{
    BASE_API_MSG *message=(BASE_API_MSG *)input;(void)reply;
    ++dispatched;
    message->u.GetNextVDMCommand.WaitObjectForVDM=(HANDLE)(ULONG_PTR)stream_receipt;
    message->u.GetNextVDMCommand.StdIn=(HANDLE)(ULONG_PTR)stream_receipt;
    message->u.GetNextVDMCommand.StdOut=message->u.GetNextVDMCommand.StdIn;
    message->u.GetNextVDMCommand.StdErr=message->u.GetNextVDMCommand.StdIn;
    return STATUS_SUCCESS;
}
static DWORD reject_wait(compat_base_broker_vdm_receipts *table,DWORD gen,DWORD receipt,DWORD role,HANDLE *event)
{
    (void)table;(void)gen;(void)event;
    assert(role==COMPAT_BASE_BROKER_VDM_WORKER_WAIT && receipt==stream_receipt);
    ++wait_resolved;return ERROR_INVALID_HANDLE;
}
#define BaseSrvGetNextVDMCommand test_get
#define compat_base_broker_vdm_receipt_resolve reject_wait
#define CloseHandle tracked_close
#include "ntsrv-exe/opennt/source/base_service.c"
#undef CloseHandle
#undef compat_base_broker_vdm_receipt_resolve
#undef BaseSrvGetNextVDMCommand

static void export_cases(void)
{
    for(unsigned alias=0;alias<2;++alias)for(unsigned failure=0;failure<9;++failure) {
        HANDLE reader=NULL,file=NULL,wait=NULL,pipes[3],files[3];
        VDM_GET_RESULT reply={0};VDM_GET input={0};
        DWORD got,flags;char byte;
        BOOL sparse=failure==8 || (!alias && failure==4);
        BOOL with_wait=failure<5;
        assert(CreatePipe(&reader,&sources[0],NULL,0));
        file=CreateFileW(L"NUL",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        assert(file!=INVALID_HANDLE_VALUE);
        sources[1]=sparse ? NULL : sources[0];sources[2]=alias ? sources[0] : file;
        wait_source=with_wait ? CreateEventW(NULL,TRUE,FALSE,NULL) : NULL;
        assert(!with_wait || wait_source);
        ZeroMemory(closed,sizeof(closed));allocations=duplicates=0;
        fail_alloc=failure==1 || failure==6;
        fail_dup=with_wait && !sparse && failure>=2 ? failure-1 :
            failure==7 ? 1 : (alias && failure==8 ? 1 : 0);
        assert(!Server_Get(NULL,NULL,NULL,NULL,1,&input,&wait,pipes,files,&reply));
        assert(rpc_error==(DWORD)(fail_alloc ? ERROR_NOT_ENOUGH_MEMORY :
            fail_dup ? ERROR_ACCESS_DENIED : ERROR_SUCCESS));
        if(rpc_error) {
            for(unsigned i=0;i<3;i++)assert(!pipes[i] && !files[i]);
            assert(!wait && !reply.fields[0].size && !reply.fields[0].data);
            if(fail_alloc) {
                assert(!closed[0] && !closed[1] && !closed[2]);
                CloseHandle(sources[0]);
                if(!alias)CloseHandle(file);
            } else assert(closed[0]==1 && closed[1]==!sparse && closed[2]==1);
        } else {
            assert(!closed[0] && !closed[1] && !closed[2]);
            assert(reply.fields[0].size==4 && reply.fields[0].data && !!wait==with_wait);
            assert(pipes[0] && !!pipes[1]==!sparse && !!pipes[2]==alias);
            assert(!files[0] && !files[1] && !!files[2]==!alias);
            assert(duplicates==with_wait+alias+!sparse);
            if(wait)assert(CloseHandle(wait));
            for(unsigned i=0;i<3;i++) {
                if(pipes[i])assert(CloseHandle(pipes[i]));
                if(files[i])assert(CloseHandle(files[i]));
            }
            common_base_srv_release_get_command(&reply);
        }
        if(wait_source)assert(GetHandleInformation(wait_source,&flags));
        assert(!ReadFile(reader,&byte,1,&got,NULL) && GetLastError()==ERROR_BROKEN_PIPE);
        CloseHandle(reader);if(wait_source)CloseHandle(wait_source);if(alias)CloseHandle(file);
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
    assert(!compat_base_broker_vdm_receipt_accept(&connection->streams,COMPAT_BASE_BROKER_VDM_STDIN,sources[0],&stream_receipt));
    CloseHandle(sources[0]);
    assert(!compat_base_broker_vdm_receipt_resolve(&connection->streams,generation,stream_receipt,COMPAT_BASE_BROKER_VDM_STDIN,&sources[0]));
    sources[1]=sources[2]=sources[0];
    request.state=ASKING_FOR_ENVIRONMENT;
    request.present=1;
    request.capacity[0]=4;
    assert(OpenNtBaseServiceGet(connection,GetCurrentProcessId(),generation,&request,&reply,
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
