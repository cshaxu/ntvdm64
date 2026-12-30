/* Actual host RPC management provider, isolated process-qualified endpoint.
 * Exercises the production query and generated client with native RPC. */
#include <windows.h>
#include <rpc.h>
#include <stdio.h>
#include <stdlib.h>
#include "common/rpc/interface_query_interface.h"

static volatile LONG common_rpc_test_mode,common_rpc_test_calls,common_rpc_test_allocations;
static HANDLE common_rpc_test_release,common_rpc_test_entered;
static unsigned common_rpc_test_checks,common_rpc_test_failures;
#define COMMON_RPC_TEST_CHECK(x) do{++common_rpc_test_checks;if(!(x)){++common_rpc_test_failures;fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);}}while(0)
void *__RPC_USER MIDL_user_allocate(size_t bytes)
{void *ptr=malloc(bytes);if(ptr)InterlockedIncrement(&common_rpc_test_allocations);return ptr;}
void __RPC_USER MIDL_user_free(void *ptr)
{if(ptr){InterlockedDecrement(&common_rpc_test_allocations);free(ptr);}}
/* RPCRT4 also owns server and thread-pool handles in this process.
 * Observe only the real completion events owned by the client. */
static HANDLE common_rpc_test_event;
static unsigned common_rpc_test_created;
static HANDLE common_rpc_test_create(LPSECURITY_ATTRIBUTES sa,BOOL manual,BOOL initial,LPCWSTR name)
{
    COMMON_RPC_TEST_CHECK(!common_rpc_test_event);
    common_rpc_test_event=CreateEventW(sa,manual,initial,name);
    if(common_rpc_test_event)++common_rpc_test_created;
    return common_rpc_test_event;
}
static BOOL common_rpc_test_close(HANDLE event)
{
    COMMON_RPC_TEST_CHECK(event && event==common_rpc_test_event);
    BOOL closed=CloseHandle(event);
    COMMON_RPC_TEST_CHECK(closed);
    if(closed)common_rpc_test_event=NULL;
    return closed;
}
/* Freeze only the caller's budget clock while the real server owns this
 * request. Completion after RpcAsyncCancelCall still uses the kernel event. */
static ULONGLONG common_rpc_test_now;
static ULONGLONG common_rpc_test_tick(void)
{
    return common_rpc_test_now ? common_rpc_test_now : GetTickCount64();
}
static DWORD common_rpc_test_wait(HANDLE event,DWORD timeout)
{
    if(!common_rpc_test_now || timeout==INFINITE)return WaitForSingleObject(event,timeout);
    COMMON_RPC_TEST_CHECK(event==common_rpc_test_event);
    COMMON_RPC_TEST_CHECK(WaitForSingleObject(common_rpc_test_entered,10000)==WAIT_OBJECT_0);
    common_rpc_test_now+=timeout;
    DWORD result=WaitForSingleObject(event,0);
    COMMON_RPC_TEST_CHECK(result==WAIT_TIMEOUT);
    return result;
}
#define GetTickCount64 common_rpc_test_tick
#define WaitForSingleObject common_rpc_test_wait
#define CreateEventW common_rpc_test_create
#define CloseHandle common_rpc_test_close
#include "common/rpc/interface_query.c"
#undef CloseHandle
#undef CreateEventW
#undef WaitForSingleObject
#undef GetTickCount64

static int RPC_ENTRY common_rpc_test_authorize(RPC_BINDING_HANDLE binding,unsigned long op,RPC_STATUS *status)
{
    LONG action=InterlockedCompareExchange(&common_rpc_test_mode,0,0);
    (void)binding;(void)op;InterlockedIncrement(&common_rpc_test_calls);*status=RPC_S_OK;
    if(action==1){*status=RPC_S_ACCESS_DENIED;return FALSE;}
    if(action==2 || action==3){
        SetEvent(common_rpc_test_entered);
        WaitForSingleObject(common_rpc_test_release,action==2?12000:4000);
        if(action==2)SetEvent(common_rpc_test_entered);
    }
    return TRUE;
}
static void common_rpc_test_deadline(RPC_BINDING_HANDLE binding,RPC_IF_ID *expected,LONG mode,DWORD budget,DWORD limit)
{
    InterlockedExchange(&common_rpc_test_mode,mode);
    ULONGLONG start=GetTickCount64();
    common_rpc_test_now=start;
    COMMON_RPC_TEST_CHECK(common_rpc_classify_interface(binding,expected,start+budget)==ERROR_TIMEOUT);
    COMMON_RPC_TEST_CHECK(common_rpc_test_now-start==budget);
    common_rpc_test_now=0;
    ULONGLONG elapsed=GetTickCount64()-start;
    COMMON_RPC_TEST_CHECK(elapsed<limit);
    printf("deadline budget=%lu elapsed=%llu\n",budget,elapsed);
}
int main(void)
{
    RPC_SERVER_INTERFACE iface={0};
    RPC_IF_ID expected;
    RPC_BINDING_HANDLE binding=NULL;
    RPC_WSTR text=NULL;
    WCHAR endpoint[80];
    DWORD error,before,index;
    common_rpc_test_release=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!common_rpc_test_release)return 1;
    common_rpc_test_entered=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!common_rpc_test_entered){CloseHandle(common_rpc_test_release);return 1;}
    iface.Length=sizeof(iface);
    UuidFromStringA((RPC_CSTR)"77a49066-7aa9-42cd-96cb-ea379da350c4",&iface.InterfaceId.SyntaxGUID);
    iface.InterfaceId.SyntaxVersion.MajorVersion=1;
    UuidFromStringA((RPC_CSTR)"8a885d04-1ceb-11c9-9fe8-08002b104860",&iface.TransferSyntax.SyntaxGUID);
    iface.TransferSyntax.SyntaxVersion.MajorVersion=2;
    expected.Uuid=iface.InterfaceId.SyntaxGUID;expected.VersMajor=1;expected.VersMinor=0;
    swprintf_s(endpoint,80,L"ntvdm-interface-query-%lu",GetCurrentProcessId());
    error=RpcServerUseProtseqEpW((RPC_WSTR)L"ncalrpc",10,(RPC_WSTR)endpoint,NULL);
    if(!error)error=RpcServerRegisterIf(&iface,NULL,NULL);
    if(!error)error=RpcMgmtSetAuthorizationFn(common_rpc_test_authorize);
    if(!error)error=RpcServerListen(1,10,TRUE);
    if(!error)error=RpcStringBindingComposeW(NULL,(RPC_WSTR)L"ncalrpc",NULL,(RPC_WSTR)endpoint,NULL,&text);
    if(!error)error=RpcBindingFromStringBindingW(text,&binding);
    if(text)RpcStringFreeW(&text);
    COMMON_RPC_TEST_CHECK(!error);if(error)goto done;
    COMMON_RPC_TEST_CHECK(common_rpc_classify_interface(binding,&expected,GetTickCount64()+10000)==RPC_S_SERVER_UNAVAILABLE);
    expected.VersMajor=2;
    COMMON_RPC_TEST_CHECK(common_rpc_classify_interface(binding,&expected,GetTickCount64()+10000)==ERROR_REVISION_MISMATCH);
    expected.VersMajor=1;expected.VersMinor=1;
    COMMON_RPC_TEST_CHECK(common_rpc_classify_interface(binding,&expected,GetTickCount64()+10000)==ERROR_REVISION_MISMATCH);
    ++expected.Uuid.Data1;
    COMMON_RPC_TEST_CHECK(common_rpc_classify_interface(binding,&expected,GetTickCount64()+10000)==RPC_S_SERVER_UNAVAILABLE);
    --expected.Uuid.Data1;
    InterlockedExchange(&common_rpc_test_mode,1);
    COMMON_RPC_TEST_CHECK(common_rpc_classify_interface(binding,&expected,GetTickCount64()+10000)==RPC_S_ACCESS_DENIED);
    index=(DWORD)InterlockedCompareExchange(&common_rpc_test_calls,0,0);
    COMMON_RPC_TEST_CHECK(common_rpc_classify_interface(binding,&expected,GetTickCount64()-1)==ERROR_TIMEOUT);
    COMMON_RPC_TEST_CHECK((DWORD)InterlockedCompareExchange(&common_rpc_test_calls,0,0)==index);
    InterlockedExchange(&common_rpc_test_mode,0);
    before=common_rpc_test_created;
    for(index=0;index<16;++index){
        COMMON_RPC_TEST_CHECK(common_rpc_classify_interface(binding,&expected,GetTickCount64()+10000)==ERROR_REVISION_MISMATCH);
        COMMON_RPC_TEST_CHECK(!common_rpc_test_event && !common_rpc_test_allocations);
    }
    COMMON_RPC_TEST_CHECK(common_rpc_test_created-before==16);
    common_rpc_test_deadline(binding,&expected,2,800,1800);
    InterlockedExchange(&common_rpc_test_mode,0);
    COMMON_RPC_TEST_CHECK(SetEvent(common_rpc_test_release));
    COMMON_RPC_TEST_CHECK(RpcServerUnregisterIf(&iface,NULL,TRUE)==RPC_S_OK);
    /* Unregistering the test interface does not drain the management callback. */
    COMMON_RPC_TEST_CHECK(WaitForSingleObject(common_rpc_test_entered,10000)==WAIT_OBJECT_0);
    COMMON_RPC_TEST_CHECK(ResetEvent(common_rpc_test_release));
    COMMON_RPC_TEST_CHECK(common_rpc_classify_interface(binding,&expected,GetTickCount64()+10000)==RPC_S_NO_INTERFACES);
    COMMON_RPC_TEST_CHECK(RpcServerRegisterIf(&iface,NULL,NULL)==RPC_S_OK);
    /* The caller has already spent most of its budget before diagnosis. */
    common_rpc_test_deadline(binding,&expected,3,200,700);
done:
    COMMON_RPC_TEST_CHECK(SetEvent(common_rpc_test_release));
    COMMON_RPC_TEST_CHECK(!common_rpc_test_event);
    if(binding)RpcBindingFree(&binding);
    RpcMgmtStopServerListening(NULL);RpcMgmtWaitServerListen();
    RpcServerUnregisterIf(NULL,NULL,TRUE);
    COMMON_RPC_TEST_CHECK(CloseHandle(common_rpc_test_entered));
    COMMON_RPC_TEST_CHECK(CloseHandle(common_rpc_test_release));
    COMMON_RPC_TEST_CHECK(!InterlockedCompareExchange(&common_rpc_test_allocations,0,0));
    printf("RPC-INTERFACE-QUERY checks=%u failures=%u allocations=%ld\n",common_rpc_test_checks,common_rpc_test_failures,common_rpc_test_allocations);
    return common_rpc_test_failures?1:0;
}
