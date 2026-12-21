#include <windows.h>
#include <stdio.h>
#include "lib-win32/process-observation/observation.h"
static HANDLE entered,release_callback;
static volatile LONG calls;
static VOID CALLBACK on_exit(void *context,BOOLEAN timed_out)
{
    (void)context;
    if(!timed_out)InterlockedIncrement(&calls);
    SetEvent(entered);
    WaitForSingleObject(release_callback,5000);
}
static DWORD WINAPI drain_thread(void *value)
{return UnregisterWaitEx((HANDLE)value,INVALID_HANDLE_VALUE) ? 0 : GetLastError();}
static BOOL child_parent_test(void)
{
    STARTUPINFOW startup={0};PROCESS_INFORMATION child={0};
    WCHAR command[]=L"cmd.exe /c exit 0";ULONG_PTR parent=0;BOOL ok=FALSE;
    startup.cb=sizeof(startup);
    if(!CreateProcessW(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
        NULL,NULL,&startup,&child))return FALSE;
    if(win32_process_observation_parent(child.hProcess,&parent)==ERROR_SUCCESS &&
        parent==(ULONG_PTR)GetCurrentProcessId() && ResumeThread(child.hThread)!=(DWORD)-1 &&
        WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0)ok=TRUE;
    if(!ok) { TerminateProcess(child.hProcess,1);WaitForSingleObject(child.hProcess,5000); }
    CloseHandle(child.hThread);CloseHandle(child.hProcess);return ok;
}
#define CHECK(x) do{if(!(x)){fprintf(stderr,"process observation failed line %d error=%lu\n",__LINE__,GetLastError());return 1;}++checks;}while(0)
int main(void)
{
    int checks=0;HANDLE retained=NULL,signal=NULL,wait=NULL,drainer=NULL;
    WCHAR image[32768];DWORD capacity=ARRAYSIZE(image);ULONG_PTR parent=123;
    CHECK(child_parent_test());
    CHECK(win32_process_observation_parent((HANDLE)(ULONG_PTR)0x7fffffff,&parent)==ERROR_NOT_SUPPORTED && !parent);
    CHECK(win32_process_observation_parent(GetCurrentProcess(),NULL)==ERROR_INVALID_PARAMETER);
    CHECK(win32_process_observation_retain(GetCurrentProcess(),&retained));
    CHECK(retained!=NULL && GetProcessId(retained)==GetCurrentProcessId());
    CHECK(win32_process_observation_created(retained)!=0);
    CHECK(QueryFullProcessImageNameW(retained,0,image,&capacity) && image[0]);
    CloseHandle(retained);retained=NULL;
    CHECK(!win32_process_observation_retain(INVALID_HANDLE_VALUE,&retained) || (retained && CloseHandle(retained)));
    /* Explicitly invalid non-pseudohandle must not be retained. */
    retained=NULL;CHECK(!win32_process_observation_retain((HANDLE)(ULONG_PTR)0x7fffffff,&retained) && !retained);
    CHECK(!win32_process_observation_created((HANDLE)(ULONG_PTR)0x7fffffff));
    CHECK(!GetProcessId((HANDLE)(ULONG_PTR)0x7fffffff));
    CHECK(!QueryFullProcessImageNameW((HANDLE)(ULONG_PTR)0x7fffffff,0,image,&capacity));
    entered=CreateEventW(NULL,TRUE,FALSE,NULL);release_callback=CreateEventW(NULL,TRUE,FALSE,NULL);signal=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(entered && release_callback && signal);
    CHECK(RegisterWaitForSingleObject(&wait,signal,on_exit,NULL,INFINITE,WT_EXECUTEONLYONCE));
    CHECK(SetEvent(signal) && WaitForSingleObject(entered,5000)==WAIT_OBJECT_0 && calls==1);
    drainer=CreateThread(NULL,0,drain_thread,wait,0,NULL);CHECK(drainer!=NULL);
    CHECK(WaitForSingleObject(drainer,100)==WAIT_TIMEOUT);
    CHECK(SetEvent(release_callback) && WaitForSingleObject(drainer,5000)==WAIT_OBJECT_0);
    {DWORD exit_code=1;CHECK(GetExitCodeThread(drainer,&exit_code) && exit_code==0);}
    CHECK(calls==1);
    CloseHandle(drainer);CloseHandle(signal);CloseHandle(release_callback);CloseHandle(entered);
    printf("PASS process observation lifecycle checks=%d\n",checks);return 0;
}
