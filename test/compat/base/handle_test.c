#include <nt.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include "compat/base/base_transport_interface.h"
#include <stdio.h>

#define COMPAT_BASE_TEST_CHECK(value) do { if (!(value)) { fprintf(stderr,"FAIL %d\n",__LINE__);return 1; } } while (0)

static unsigned compat_base_test_queries;
static HANDLE compat_base_test_screen=(HANDLE)16;
static BOOL compat_base_test_mode(HANDLE handle,DWORD *mode)
{
    ++compat_base_test_queries;
    *mode=0;
    SetLastError(ERROR_INVALID_HANDLE);
    return handle==compat_base_test_screen;
}
#define GetConsoleMode compat_base_test_mode
#include "../../../src/compat/base/launch_dispatch.c"
#undef GetConsoleMode

int main(void)
{
    SetLastError(0x1234);
    COMPAT_BASE_TEST_CHECK(compat_base_is_console_handle((HANDLE)7));
    COMPAT_BASE_TEST_CHECK(compat_base_is_console_handle((HANDLE)MAXWORD));
    COMPAT_BASE_TEST_CHECK(!compat_base_is_console_handle(NULL));
    COMPAT_BASE_TEST_CHECK(!compat_base_is_console_handle(INVALID_HANDLE_VALUE));
    COMPAT_BASE_TEST_CHECK(!compat_base_test_queries && GetLastError()==0x1234);
    /* Two pipe ends, a disk file and a wide handle with the legacy low bits. */
    HANDLE rejected[]={(HANDLE)4,(HANDLE)8,(HANDLE)12,(HANDLE)0x10000007};
    for(unsigned i=0;i<ARRAYSIZE(rejected);++i){
        COMPAT_BASE_TEST_CHECK(!compat_base_is_console_handle(rejected[i]));
        COMPAT_BASE_TEST_CHECK(compat_base_test_queries==i+1 && GetLastError()==0x1234);
    }
    COMPAT_BASE_TEST_CHECK(compat_base_is_console_handle(compat_base_test_screen));
    COMPAT_BASE_TEST_CHECK(compat_base_test_queries==ARRAYSIZE(rejected)+1 && GetLastError()==0x1234);
    puts("PASS: XP console mask, mode query and LastError");
    return 0;
}
