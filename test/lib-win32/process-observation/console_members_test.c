/* Fault injection of the exact production snapshot implementation. Console
 * identity, joining and quiescence decisions remain separate owner tests. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "lib-win32/process-observation/console_members_interface.h"

static DWORD lib_win32_process_observation_test_sequence[8],lib_win32_process_observation_test_errors[8],lib_win32_process_observation_test_calls,lib_win32_process_observation_test_allocations,lib_win32_process_observation_test_frees,lib_win32_process_observation_test_live,lib_win32_process_observation_test_fail_alloc;
static DWORD lib_win32_process_observation_test_checks,lib_win32_process_observation_test_failures;
#define LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(x) do { ++lib_win32_process_observation_test_checks; if(!(x)) { ++lib_win32_process_observation_test_failures;printf("FAIL line %u: %s\n",__LINE__,#x); } } while(0)
static LPVOID lib_win32_process_observation_test_fake_alloc(HANDLE heap,DWORD flags,SIZE_T bytes)
{
    void *value;
    (void)heap;(void)flags;++lib_win32_process_observation_test_allocations;
    if(lib_win32_process_observation_test_allocations==lib_win32_process_observation_test_fail_alloc)return NULL;
    value=malloc(bytes);if(value)++lib_win32_process_observation_test_live;
    return value;
}
static BOOL lib_win32_process_observation_test_fake_free(HANDLE heap,DWORD flags,LPVOID value)
{
    (void)heap;(void)flags;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(value!=NULL);++lib_win32_process_observation_test_frees;--lib_win32_process_observation_test_live;free(value);return TRUE;
}
static DWORD lib_win32_process_observation_test_fake_members(LPDWORD buffer,DWORD capacity)
{
    DWORD result=lib_win32_process_observation_test_sequence[lib_win32_process_observation_test_calls],error=lib_win32_process_observation_test_errors[lib_win32_process_observation_test_calls],i;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_test_calls<ARRAYSIZE(lib_win32_process_observation_test_sequence));++lib_win32_process_observation_test_calls;
    for(i=0;i<min(result,capacity);++i)buffer[i]=100+i;
    SetLastError(error);return result;
}
#define HeapAlloc lib_win32_process_observation_test_fake_alloc
#define HeapFree lib_win32_process_observation_test_fake_free
#define GetConsoleProcessList lib_win32_process_observation_test_fake_members
#include "lib-win32/process-observation/console_members.c"
#undef GetConsoleProcessList
#undef HeapFree
#undef HeapAlloc

static void lib_win32_process_observation_test_reset(void)
{
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_test_live==0);ZeroMemory(lib_win32_process_observation_test_sequence,sizeof(lib_win32_process_observation_test_sequence));ZeroMemory(lib_win32_process_observation_test_errors,sizeof(lib_win32_process_observation_test_errors));
    lib_win32_process_observation_test_calls=lib_win32_process_observation_test_allocations=lib_win32_process_observation_test_frees=lib_win32_process_observation_test_fail_alloc=0;
}
int main(void)
{
    DWORD *members=NULL,count=0,error;
    lib_win32_process_observation_test_reset();lib_win32_process_observation_test_sequence[0]=3;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(16,4096,0,&members,&count)==0);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(count==3 && members && members[2]==102 && lib_win32_process_observation_test_calls==1 && lib_win32_process_observation_test_live==1);
    lib_win32_process_observation_console_members_release(members);LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_test_live==0 && lib_win32_process_observation_test_frees==1);
    lib_win32_process_observation_test_reset();lib_win32_process_observation_test_sequence[0]=20;lib_win32_process_observation_test_sequence[1]=25;lib_win32_process_observation_test_sequence[2]=24;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(16,4096,0,&members,&count)==0);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(count==24 && lib_win32_process_observation_test_calls==3 && lib_win32_process_observation_test_allocations==3 && lib_win32_process_observation_test_frees==2);
    lib_win32_process_observation_console_members_release(members);LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_test_live==0);
    lib_win32_process_observation_test_reset();lib_win32_process_observation_test_sequence[0]=40;lib_win32_process_observation_test_sequence[1]=41;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(32,4096,2,&members,&count)==ERROR_RETRY);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!members && !count && lib_win32_process_observation_test_calls==2 && lib_win32_process_observation_test_live==0);
    lib_win32_process_observation_test_reset();lib_win32_process_observation_test_sequence[0]=4097;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(32,4096,2,&members,&count)==ERROR_BUFFER_OVERFLOW);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!members && !count && lib_win32_process_observation_test_live==0 && lib_win32_process_observation_test_calls==1);
    lib_win32_process_observation_test_reset();lib_win32_process_observation_test_sequence[0]=65536;lib_win32_process_observation_test_sequence[1]=65536;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(16,65536,0,&members,&count)==0);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(count==65536 && lib_win32_process_observation_test_calls==2);lib_win32_process_observation_console_members_release(members);
    lib_win32_process_observation_test_reset();lib_win32_process_observation_test_sequence[0]=65537;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(16,65536,0,&members,&count)==ERROR_BUFFER_OVERFLOW);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!members && !count && lib_win32_process_observation_test_live==0);
    lib_win32_process_observation_test_reset();lib_win32_process_observation_test_errors[0]=ERROR_INVALID_HANDLE;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(16,4096,0,&members,&count)==ERROR_INVALID_HANDLE);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!members && !count && lib_win32_process_observation_test_live==0);
    lib_win32_process_observation_test_reset();SetLastError(ERROR_ACCESS_DENIED);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(16,4096,0,&members,&count)==ERROR_GEN_FAILURE);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!members && !count && lib_win32_process_observation_test_live==0);
    lib_win32_process_observation_test_reset();lib_win32_process_observation_test_fail_alloc=1;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(16,4096,0,&members,&count)==ERROR_NOT_ENOUGH_MEMORY);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!members && !count && !lib_win32_process_observation_test_calls && lib_win32_process_observation_test_live==0);
    lib_win32_process_observation_test_reset();lib_win32_process_observation_test_sequence[0]=40;lib_win32_process_observation_test_fail_alloc=2;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(16,4096,0,&members,&count)==ERROR_NOT_ENOUGH_MEMORY);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!members && !count && lib_win32_process_observation_test_calls==1 && lib_win32_process_observation_test_frees==1 && lib_win32_process_observation_test_live==0);
    lib_win32_process_observation_test_reset();members=(DWORD *)1;count=99;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(0,4096,0,&members,&count)==ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!members && !count && !lib_win32_process_observation_test_allocations);
    error=lib_win32_process_observation_console_members_read(4097,4096,0,&members,&count);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(error==ERROR_INVALID_PARAMETER && !members && !count);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(1,MAXDWORD,0,&members,&count)==ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(16,4096,0,NULL,&count)==ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_console_members_read(16,4096,0,&members,NULL)==ERROR_INVALID_PARAMETER);
    lib_win32_process_observation_console_members_release(NULL);LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_test_live==0 && !lib_win32_process_observation_test_calls);
    printf("common Console snapshot checks=%lu failures=%lu\n",lib_win32_process_observation_test_checks,lib_win32_process_observation_test_failures);
    return lib_win32_process_observation_test_failures ? 1 : 0;
}
