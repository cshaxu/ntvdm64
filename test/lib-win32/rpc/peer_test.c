#include <windows.h>
#include <rpc.h>
#include <rpcasync.h>
#include <stdio.h>
static RPC_STATUS lib_win32_rpc_test_rpc_status;
static ULONG_PTR lib_win32_rpc_test_rpc_pid;

static int lib_win32_rpc_test_locality;
static DWORD lib_win32_rpc_test_process_pid, lib_win32_rpc_test_wait_result;
static RPC_STATUS lib_win32_rpc_test_mock_inquiry(RPC_BINDING_HANDLE binding, void *attributes)
{
    RPC_CALL_ATTRIBUTES_V2_W *call=attributes;
    (void)binding;
    if (call->Version!=2 || call->Flags!=(RPC_QUERY_CLIENT_PID | RPC_QUERY_IS_CLIENT_LOCAL)) return RPC_S_INVALID_ARG;
    call->ClientPID=(HANDLE)lib_win32_rpc_test_rpc_pid; call->IsClientLocal=lib_win32_rpc_test_locality; return lib_win32_rpc_test_rpc_status;
}
static DWORD lib_win32_rpc_test_mock_process_id(HANDLE process) { (void)process; return lib_win32_rpc_test_process_pid; }
static DWORD lib_win32_rpc_test_mock_wait(HANDLE process,DWORD timeout)
{
    return process==(HANDLE)1 && timeout==0 ? lib_win32_rpc_test_wait_result : WAIT_FAILED;
}
#define RpcServerInqCallAttributesW lib_win32_rpc_test_mock_inquiry
#define GetProcessId lib_win32_rpc_test_mock_process_id
#define WaitForSingleObject lib_win32_rpc_test_mock_wait
#include "lib-win32/rpc/peer.c"
#define LIB_WIN32_RPC_TEST_CHECK(x) do { if(!(x)){fprintf(stderr,"peer check failed line %d\n",__LINE__); return 1;} ++checks; } while(0)
int main(void)
{
    DWORD pid=99; int checks=0;
    lib_win32_rpc_test_rpc_status=RPC_S_OK;lib_win32_rpc_test_rpc_pid=42;lib_win32_rpc_test_process_pid=42;lib_win32_rpc_test_locality=rcclLocal;lib_win32_rpc_test_wait_result=WAIT_TIMEOUT;
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_local_peer_process(NULL,(HANDLE)1,NULL)==RPC_S_INVALID_ARG);
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_local_peer_process(NULL,(HANDLE)1,&pid)==RPC_S_OK && pid==42);
    lib_win32_rpc_test_rpc_status=RPC_S_SERVER_UNAVAILABLE;pid=99;
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_local_peer_process(NULL,(HANDLE)1,&pid)==RPC_S_SERVER_UNAVAILABLE && pid==0);
    lib_win32_rpc_test_rpc_status=RPC_S_OK;lib_win32_rpc_test_locality=rcclRemote;pid=99;
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_local_peer_process(NULL,(HANDLE)1,&pid)==RPC_S_ACCESS_DENIED && pid==0);
    lib_win32_rpc_test_locality=rcclLocal;lib_win32_rpc_test_rpc_pid=43;pid=99;
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_local_peer_process(NULL,(HANDLE)1,&pid)==RPC_S_ACCESS_DENIED && pid==0);
#ifdef _WIN64
    lib_win32_rpc_test_rpc_pid=((ULONG_PTR)1<<32)|42;pid=99;
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_local_peer_process(NULL,(HANDLE)1,&pid)==RPC_S_ACCESS_DENIED && pid==0);
#endif
    lib_win32_rpc_test_rpc_pid=42;lib_win32_rpc_test_process_pid=0;pid=99;
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_local_peer_process(NULL,(HANDLE)1,&pid)==RPC_S_ACCESS_DENIED && pid==0);
    lib_win32_rpc_test_process_pid=42;lib_win32_rpc_test_wait_result=WAIT_OBJECT_0;pid=99;
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_local_peer_process(NULL,(HANDLE)1,&pid)==RPC_S_ACCESS_DENIED && pid==0);
    lib_win32_rpc_test_wait_result=WAIT_FAILED;pid=99;
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_local_peer_process(NULL,(HANDLE)1,&pid)==RPC_S_ACCESS_DENIED && pid==0);
    printf("PASS Win32 RPC peer matching checks=%d\n",checks);return 0;
}
