#include <windows.h>
#include <stdio.h>
#include "lib-win32/process-observation/observation_interface.h"
static HANDLE lib_win32_process_observation_test_entered,lib_win32_process_observation_test_release_callback;
static volatile LONG lib_win32_process_observation_test_calls;
static VOID CALLBACK lib_win32_process_observation_test_on_exit(void *context,BOOLEAN timed_out)
{
    (void)context;
    if(!timed_out)InterlockedIncrement(&lib_win32_process_observation_test_calls);
    SetEvent(lib_win32_process_observation_test_entered);
    WaitForSingleObject(lib_win32_process_observation_test_release_callback,5000);
}
static DWORD WINAPI lib_win32_process_observation_test_drain_thread(void *value)
{return UnregisterWaitEx((HANDLE)value,INVALID_HANDLE_VALUE) ? 0 : GetLastError();}
static BOOL lib_win32_process_observation_test_child_parent_test(void)
{
    STARTUPINFOW startup={0};PROCESS_INFORMATION child={0};
    WCHAR command[]=L"cmd.exe /c exit 0";ULONG_PTR parent=0;BOOL ok=FALSE;
    startup.cb=sizeof(startup);
    if(!CreateProcessW(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
        NULL,NULL,&startup,&child))return FALSE;
    if(lib_win32_process_observation_parent(child.hProcess,&parent)==ERROR_SUCCESS &&
        parent==(ULONG_PTR)GetCurrentProcessId() && ResumeThread(child.hThread)!=(DWORD)-1 &&
        WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0)ok=TRUE;
    if(!ok) { TerminateProcess(child.hProcess,1);WaitForSingleObject(child.hProcess,5000); }
    CloseHandle(child.hThread);CloseHandle(child.hProcess);return ok;
}
#define LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(x) do{if(!(x)){fprintf(stderr,"process observation failed line %d error=%lu\n",__LINE__,GetLastError());return 1;}++checks;}while(0)
int main(void)
{
    int checks=0;HANDLE retained=NULL,signal=NULL,wait=NULL,drainer=NULL;
    WCHAR image[32768];DWORD capacity=ARRAYSIZE(image);ULONG_PTR parent=123;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_test_child_parent_test());
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_parent((HANDLE)(ULONG_PTR)0x7fffffff,&parent)==ERROR_NOT_SUPPORTED && !parent);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_parent(GetCurrentProcess(),NULL)==ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_retain(GetCurrentProcess(),&retained));
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(retained!=NULL && GetProcessId(retained)==GetCurrentProcessId());
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_created(retained)!=0);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(QueryFullProcessImageNameW(retained,0,image,&capacity) && image[0]);
    CloseHandle(retained);retained=NULL;
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!lib_win32_process_observation_retain(INVALID_HANDLE_VALUE,&retained) || (retained && CloseHandle(retained)));
    /* Explicitly invalid non-pseudohandle must not be retained. */
    retained=NULL;LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!lib_win32_process_observation_retain((HANDLE)(ULONG_PTR)0x7fffffff,&retained) && !retained);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!lib_win32_process_observation_created((HANDLE)(ULONG_PTR)0x7fffffff));
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!GetProcessId((HANDLE)(ULONG_PTR)0x7fffffff));
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(!QueryFullProcessImageNameW((HANDLE)(ULONG_PTR)0x7fffffff,0,image,&capacity));
    lib_win32_process_observation_test_entered=CreateEventW(NULL,TRUE,FALSE,NULL);lib_win32_process_observation_test_release_callback=CreateEventW(NULL,TRUE,FALSE,NULL);signal=CreateEventW(NULL,TRUE,FALSE,NULL);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_test_entered && lib_win32_process_observation_test_release_callback && signal);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(RegisterWaitForSingleObject(&wait,signal,lib_win32_process_observation_test_on_exit,NULL,INFINITE,WT_EXECUTEONLYONCE));
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(SetEvent(signal) && WaitForSingleObject(lib_win32_process_observation_test_entered,5000)==WAIT_OBJECT_0 && lib_win32_process_observation_test_calls==1);
    drainer=CreateThread(NULL,0,lib_win32_process_observation_test_drain_thread,wait,0,NULL);LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(drainer!=NULL);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(WaitForSingleObject(drainer,100)==WAIT_TIMEOUT);
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(SetEvent(lib_win32_process_observation_test_release_callback) && WaitForSingleObject(drainer,5000)==WAIT_OBJECT_0);
    {DWORD exit_code=1;LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(GetExitCodeThread(drainer,&exit_code) && exit_code==0);}
    LIB_WIN32_PROCESS_OBSERVATION_TEST_CHECK(lib_win32_process_observation_test_calls==1);
    CloseHandle(drainer);CloseHandle(signal);CloseHandle(lib_win32_process_observation_test_release_callback);CloseHandle(lib_win32_process_observation_test_entered);
    printf("PASS process observation lifecycle checks=%d\n",checks);return 0;
}
