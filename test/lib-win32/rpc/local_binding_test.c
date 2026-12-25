#include "lib-win32/rpc/local_binding_interface.h"
#include <stdio.h>

static unsigned lib_win32_rpc_test_checks,lib_win32_rpc_test_failures,lib_win32_rpc_test_step,lib_win32_rpc_test_string_live,lib_win32_rpc_test_binding_live,lib_win32_rpc_test_failing_step;
static RPC_STATUS lib_win32_rpc_test_injected;
#define LIB_WIN32_RPC_TEST_CHECK(x) do {++lib_win32_rpc_test_checks;if(!(x)){++lib_win32_rpc_test_failures;printf("FAIL %u %s\n",__LINE__,#x);}} while(0)
static RPC_STATUS lib_win32_rpc_test_compose(RPC_WSTR uuid,RPC_WSTR protocol,RPC_WSTR address,
    RPC_WSTR endpoint,RPC_WSTR options,RPC_WSTR *text)
{
    LIB_WIN32_RPC_TEST_CHECK(!uuid && !address && !options);
    LIB_WIN32_RPC_TEST_CHECK(!wcscmp((WCHAR *)protocol,L"ncalrpc") && !wcscmp((WCHAR *)endpoint,L"test-endpoint"));
    LIB_WIN32_RPC_TEST_CHECK(++lib_win32_rpc_test_step==1);
    if(lib_win32_rpc_test_failing_step==lib_win32_rpc_test_step)return lib_win32_rpc_test_injected;
    *text=(RPC_WSTR)L"test-string";++lib_win32_rpc_test_string_live;return RPC_S_OK;
}
static RPC_STATUS lib_win32_rpc_test_from_string(RPC_WSTR text,RPC_BINDING_HANDLE *binding)
{
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_test_string_live==1 && !wcscmp((WCHAR *)text,L"test-string"));
    LIB_WIN32_RPC_TEST_CHECK(++lib_win32_rpc_test_step==2);
    if(lib_win32_rpc_test_failing_step==lib_win32_rpc_test_step)return lib_win32_rpc_test_injected;
    *binding=(RPC_BINDING_HANDLE)(ULONG_PTR)123;++lib_win32_rpc_test_binding_live;return RPC_S_OK;
}
static RPC_STATUS lib_win32_rpc_test_authenticate(RPC_BINDING_HANDLE binding,RPC_WSTR principal,
    ULONG level,ULONG service,RPC_AUTH_IDENTITY_HANDLE identity,ULONG authorization)
{
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_test_binding_live==1 && binding==(RPC_BINDING_HANDLE)(ULONG_PTR)123);
    LIB_WIN32_RPC_TEST_CHECK(!principal && !identity && level==RPC_C_AUTHN_LEVEL_PKT_PRIVACY &&
        service==RPC_C_AUTHN_WINNT && authorization==RPC_C_AUTHZ_NONE);
    LIB_WIN32_RPC_TEST_CHECK(++lib_win32_rpc_test_step==3);
    return lib_win32_rpc_test_failing_step==lib_win32_rpc_test_step ? lib_win32_rpc_test_injected : RPC_S_OK;
}
static RPC_STATUS lib_win32_rpc_test_free_binding(RPC_BINDING_HANDLE *binding)
{
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_test_binding_live==1 && *binding==(RPC_BINDING_HANDLE)(ULONG_PTR)123);
    --lib_win32_rpc_test_binding_live;*binding=NULL;return RPC_S_OK;
}
static RPC_STATUS lib_win32_rpc_test_free_string(RPC_WSTR *text)
{
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_test_string_live==1 && *text);--lib_win32_rpc_test_string_live;*text=NULL;return RPC_S_OK;
}
#define RpcStringBindingComposeW lib_win32_rpc_test_compose
#define RpcBindingFromStringBindingW lib_win32_rpc_test_from_string
#define RpcBindingSetAuthInfoW lib_win32_rpc_test_authenticate
#define RpcBindingFree lib_win32_rpc_test_free_binding
#define RpcStringFreeW lib_win32_rpc_test_free_string
#include "lib-win32/rpc/local_binding.c"

int main(void)
{
    RPC_BINDING_HANDLE binding=(RPC_BINDING_HANDLE)(ULONG_PTR)99;
    unsigned i;
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_bind_local(L"test-endpoint",NULL)==RPC_S_INVALID_ARG);
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_bind_local(NULL,&binding)==RPC_S_INVALID_ARG && !binding);
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_bind_local(L"",&binding)==RPC_S_INVALID_ARG && !binding);
    LIB_WIN32_RPC_TEST_CHECK(!lib_win32_rpc_test_step && !lib_win32_rpc_test_binding_live && !lib_win32_rpc_test_string_live);
    for(i=1;i<=3;++i) {
        lib_win32_rpc_test_failing_step=i;lib_win32_rpc_test_injected=RPC_S_ACCESS_DENIED+i;lib_win32_rpc_test_step=0;
        binding=(RPC_BINDING_HANDLE)(ULONG_PTR)99;
        LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_bind_local(L"test-endpoint",&binding)==lib_win32_rpc_test_injected);
        LIB_WIN32_RPC_TEST_CHECK(!binding && !lib_win32_rpc_test_binding_live && !lib_win32_rpc_test_string_live && lib_win32_rpc_test_step==i);
    }
    lib_win32_rpc_test_failing_step=0;lib_win32_rpc_test_step=0;
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_bind_local(L"test-endpoint",&binding)==RPC_S_OK);
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_test_binding_live==1 && !lib_win32_rpc_test_string_live && lib_win32_rpc_test_step==3);
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_test_free_binding(&binding)==RPC_S_OK && !binding && !lib_win32_rpc_test_binding_live);
    printf("COMMON-RPC-BINDING checks=%u failures=%u resources=%u\n",lib_win32_rpc_test_checks,lib_win32_rpc_test_failures,lib_win32_rpc_test_string_live+lib_win32_rpc_test_binding_live);
    return lib_win32_rpc_test_failures ? 1 : 0;
}
