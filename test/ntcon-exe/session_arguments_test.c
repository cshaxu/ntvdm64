#include "ntcon-exe/session_arguments.h"
#include <stdio.h>
#define NTCON_EXE_TEST_CHECK(x) do{++checks;if(!(x)){++failures;printf("FAIL line %d\n",__LINE__);}}while(0)
int main(void)
{
    unsigned checks=0,failures=0,i;
    UINT_PTR resource=42;
    const WCHAR *bad[]={NULL,L"",L"0x",L"-1",L"+1",L" 1",L"1 ",L"1g",L"10000000000000000"};
    for(i=0;i<sizeof(bad)/sizeof(bad[0]);++i) {
        NTCON_EXE_TEST_CHECK(!ntcon_exe_frontend_session_resource(bad[i],&resource));NTCON_EXE_TEST_CHECK(resource==42);
    }
    NTCON_EXE_TEST_CHECK(!ntcon_exe_frontend_session_resource(L"1",NULL));
    NTCON_EXE_TEST_CHECK(!ntcon_exe_frontend_session_resource(L"0",&resource));NTCON_EXE_TEST_CHECK(resource==42);
    NTCON_EXE_TEST_CHECK(!ntcon_exe_frontend_session_resource(L"0x0",&resource));NTCON_EXE_TEST_CHECK(resource==42);
    NTCON_EXE_TEST_CHECK(ntcon_exe_frontend_session_resource(L"0xAbCd",&resource));NTCON_EXE_TEST_CHECK(resource==0xabcd);
#ifdef _WIN64
    NTCON_EXE_TEST_CHECK(ntcon_exe_frontend_session_resource(L"FFFFFFFFFFFFFFFF",&resource));NTCON_EXE_TEST_CHECK(resource==UINTPTR_MAX);
    NTCON_EXE_TEST_CHECK(ntcon_exe_frontend_session_resource(L"123456789abcdef0",&resource));
    NTCON_EXE_TEST_CHECK(resource==(UINT_PTR)UINT64_C(0x123456789abcdef0));
#else
    NTCON_EXE_TEST_CHECK(!ntcon_exe_frontend_session_resource(L"100000000",&resource));
    NTCON_EXE_TEST_CHECK(resource==0xabcd);
    NTCON_EXE_TEST_CHECK(ntcon_exe_frontend_session_resource(L"FFFFFFFF",&resource));NTCON_EXE_TEST_CHECK(resource==UINTPTR_MAX);
#endif
    printf("session arguments: %u checks, %u failures, pointer bits=%u\n",checks,failures,(unsigned)(8*sizeof(resource)));
    return failures?1:0;
}
