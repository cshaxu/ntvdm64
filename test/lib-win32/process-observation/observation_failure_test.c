#include <windows.h>
#include <winternl.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#define LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(x) do { if(!(x)) { \
    fprintf(stderr,"observation failure check line %d\n",__LINE__);return 1; } } while(0)
static struct {
    BOOL available, times, registered;
    ULONG length;
    WAITORTIMERCALLBACK callback;
    HANDLE context, signaled, drained;
} lib_win32_process_observation_test_api;
static BOOL lib_win32_process_observation_test_times(HANDLE p,LPFILETIME created,LPFILETIME e,LPFILETIME k,LPFILETIME u)
{
    (void)p;(void)e;(void)k;(void)u;
    created->dwLowDateTime=77;created->dwHighDateTime=88;
    return lib_win32_process_observation_test_api.times;
}
static NTSTATUS NTAPI lib_win32_process_observation_test_query(HANDLE p,PROCESSINFOCLASS kind,PVOID buffer,ULONG bytes,PULONG used)
{
    if(p!=(HANDLE)1 || kind!=ProcessBasicInformation || bytes!=sizeof(PROCESS_BASIC_INFORMATION))return -1;
    ((PROCESS_BASIC_INFORMATION *)buffer)->Reserved3=(PVOID)42;
    *used=lib_win32_process_observation_test_api.length;
    return 0;
}
static FARPROC lib_win32_process_observation_test_proc(HMODULE dll,PCSTR name)
{
    if(!dll || strcmp(name,"NtQueryInformationProcess") || !lib_win32_process_observation_test_api.available)return NULL;
    return (FARPROC)lib_win32_process_observation_test_query;
}
static BOOL lib_win32_process_observation_test_duplicate(HANDLE from,HANDLE source,HANDLE to,PHANDLE retained,
                                                        DWORD access,BOOL inherit,DWORD flags)
{
    if(from!=(HANDLE)3 || to!=from || source!=(HANDLE)1 || inherit || flags ||
       access!=(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE))return FALSE;
    *retained=(HANDLE)4;
    return TRUE;
}
static BOOL lib_win32_process_observation_test_watch(PHANDLE out_wait,HANDLE p,WAITORTIMERCALLBACK callback,
                                                    PVOID context,ULONG ms,ULONG flags)
{
    if(!lib_win32_process_observation_test_api.registered || ms!=INFINITE || flags!=WT_EXECUTEONLYONCE ||
       p!=(HANDLE)1)return FALSE;
    lib_win32_process_observation_test_api.callback=callback;
    lib_win32_process_observation_test_api.context=context;
    *out_wait=(HANDLE)5;
    return TRUE;
}
static void lib_win32_process_observation_test_unregister(HANDLE wait,HANDLE completion)
{
    lib_win32_process_observation_test_api.drained=completion==INVALID_HANDLE_VALUE ? wait : NULL;
}
#define GetProcessTimes lib_win32_process_observation_test_times
#define GetProcAddress lib_win32_process_observation_test_proc
#define GetModuleHandleW lib_win32_process_observation_test_module
#define DuplicateHandle lib_win32_process_observation_test_duplicate
#define GetCurrentProcess lib_win32_process_observation_test_self
#define RegisterWaitForSingleObject lib_win32_process_observation_test_watch
#define UnregisterWaitEx lib_win32_process_observation_test_unregister
#define SetEvent lib_win32_process_observation_test_signal
static void lib_win32_process_observation_test_signal(HANDLE value) {lib_win32_process_observation_test_api.signaled=value;}
static HMODULE lib_win32_process_observation_test_module(PCWSTR name) {return wcscmp(name,L"ntdll.dll")?NULL:(HMODULE)1;}
static HANDLE lib_win32_process_observation_test_self(void) {return (HANDLE)3;}
#include "lib-win32/process-observation/observation.c"

int main(void)
{
    HANDLE wait=NULL,retained=NULL;
    ULONG_PTR parent=99;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!lib_win32_process_observation_created((HANDLE)1));
    lib_win32_process_observation_test_api.times=TRUE;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_created((HANDLE)1)==((88ULL<<32)|77));
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_parent((HANDLE)1,&parent)==ERROR_CALL_NOT_IMPLEMENTED && !parent);
    lib_win32_process_observation_test_api.available=TRUE;
    lib_win32_process_observation_test_api.length=sizeof(PROCESS_BASIC_INFORMATION)-1;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_parent((HANDLE)1,&parent)==ERROR_NOT_SUPPORTED && !parent);
    lib_win32_process_observation_test_api.length++;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!lib_win32_process_observation_parent((HANDLE)1,&parent) && parent==42);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_retain((HANDLE)1,&retained) && retained==(HANDLE)4);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!lib_win32_process_observation_watch((HANDLE)1,(HANDLE)2,&wait) && !wait);
    lib_win32_process_observation_test_api.registered=TRUE;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_watch((HANDLE)1,(HANDLE)2,&wait));
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_test_api.callback && !lib_win32_process_observation_test_api.signaled);
    lib_win32_process_observation_test_api.callback(lib_win32_process_observation_test_api.context,FALSE);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_test_api.signaled==(HANDLE)2);
    lib_win32_process_observation_unwatch(wait);
    lib_win32_process_observation_unwatch(NULL);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_test_api.drained==(HANDLE)5);
    puts("PASS process observation failure and lifecycle checks");
    return 0;
}
