#include "lib-win32/process-launch/attributes_interface.h"
#include <stdio.h>
#include <string.h>
#include <wchar.h>
static int lib_win32_process_launch_test_commit(void);
#define LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(x) do { if (!(x)) { fprintf(stderr,"PROCESS_CREATE_FAIL line=%d error=%lu\n",__LINE__,GetLastError()); result=1; goto cleanup; } } while (0)
int main(int argc, char **argv)
{
    WCHAR self[MAX_PATH], command[MAX_PATH+16];
    lib_win32_process_launch_attributes attributes={0};
    STARTUPINFOEXW startup={0}; PROCESS_INFORMATION child={0};
    DWORD code=0; int result=0;
    if(argc==2 && !strcmp(argv[1],"child"))return 37;
    if(lib_win32_process_launch_test_commit())return 1;
    startup.StartupInfo.cb=sizeof(startup);
    LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(!lib_win32_process_launch_attributes_init(&attributes,0,NULL,0));
    startup.lpAttributeList=attributes.list;
    LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(GetModuleFileNameW(NULL,self,MAX_PATH));
    LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" child",self)>0);
    LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(CreateProcessW(self,command,NULL,NULL,FALSE,
        CREATE_SUSPENDED|EXTENDED_STARTUPINFO_PRESENT|DETACHED_PROCESS,NULL,NULL,&startup.StartupInfo,&child));
    LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
    LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(ResumeThread(child.hThread)==1);
    LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(WaitForSingleObject(child.hProcess,10000)==WAIT_OBJECT_0);
    LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(GetExitCodeProcess(child.hProcess,&code) && code==37);
    CloseHandle(child.hThread);CloseHandle(child.hProcess);
    ZeroMemory(&child,sizeof(child));
    LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(!CreateProcessW(L"?:\\missing\\program.exe",NULL,NULL,NULL,FALSE,
        EXTENDED_STARTUPINFO_PRESENT|DETACHED_PROCESS,NULL,NULL,&startup.StartupInfo,&child));
    LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(GetLastError()!=ERROR_SUCCESS && !child.hProcess && !child.hThread);
cleanup:
    lib_win32_process_launch_attributes_destroy(&attributes);
    if(child.hProcess){
        if(WaitForSingleObject(child.hProcess,0)!=WAIT_OBJECT_0){
            TerminateProcess(child.hProcess,1);WaitForSingleObject(child.hProcess,INFINITE);
        }
        CloseHandle(child.hProcess);
    }
    if(child.hThread)CloseHandle(child.hThread);
    if(!result)puts("PROCESS_CREATE_PASS suspended=1 exit=37 failure=1");
    return result;
}

/* The real suspended child above checks the attribute ABI. Inject the exact
 * commit outcomes below without making another child or waiting for it. */
typedef struct {
    DWORD resume, error, terminated, timeout, wait;
    unsigned resumes, waits, warnings, process_closes, thread_closes;
    BOOL can_terminate;
} lib_win32_process_launch_test_record;
static lib_win32_process_launch_test_record lib_win32_process_launch_test_calls;
static DWORD lib_win32_process_launch_test_resume(HANDLE thread)
{
    if(thread==(HANDLE)2)++lib_win32_process_launch_test_calls.resumes;
    return lib_win32_process_launch_test_calls.resume;
}
static BOOL lib_win32_process_launch_test_terminate(HANDLE child,DWORD status)
{
    if(child==(HANDLE)1)lib_win32_process_launch_test_calls.terminated=status;
    return lib_win32_process_launch_test_calls.can_terminate;
}
static DWORD lib_win32_process_launch_test_wait(HANDLE child,DWORD timeout)
{
    if(child==(HANDLE)1)++lib_win32_process_launch_test_calls.waits;
    lib_win32_process_launch_test_calls.timeout=timeout;
    return lib_win32_process_launch_test_calls.wait;
}
static void lib_win32_process_launch_test_close(HANDLE handle)
{
    if(handle==(HANDLE)1)++lib_win32_process_launch_test_calls.process_closes;
    if(handle==(HANDLE)2)++lib_win32_process_launch_test_calls.thread_closes;
    lib_win32_process_launch_test_calls.error=ERROR_INVALID_HANDLE;
}
#define ResumeThread lib_win32_process_launch_test_resume
#define TerminateProcess lib_win32_process_launch_test_terminate
#define WaitForSingleObject lib_win32_process_launch_test_wait
#define CloseHandle lib_win32_process_launch_test_close
static void lib_win32_process_launch_test_warning(PCWSTR text)
{ if(text && *text)++lib_win32_process_launch_test_calls.warnings; }
static DWORD lib_win32_process_launch_test_error(void) { return lib_win32_process_launch_test_calls.error; }
static void lib_win32_process_launch_test_set_error(DWORD code) { lib_win32_process_launch_test_calls.error=code; }
#define OutputDebugStringW lib_win32_process_launch_test_warning
#define GetLastError lib_win32_process_launch_test_error
#define SetLastError lib_win32_process_launch_test_set_error
#include "lib-win32/process-launch/child.c"
static int lib_win32_process_launch_test_commit(void)
{
    static const struct {
        DWORD error, resume_result, wait;
        BOOL resume, can_terminate;
        DWORD expected;
    } rows[]={
        {0,1,0,FALSE,FALSE,0},
        {0,1,0,TRUE,FALSE,0},
        {0,MAXDWORD,WAIT_OBJECT_0,TRUE,TRUE,ERROR_ACCESS_DENIED},
        {ERROR_CANCELLED,1,WAIT_TIMEOUT,TRUE,FALSE,ERROR_CANCELLED},
        {ERROR_CANCELLED,1,WAIT_TIMEOUT,FALSE,TRUE,ERROR_CANCELLED}
    };
    int result=0;
    lib_win32_process_launch_test_record *calls=&lib_win32_process_launch_test_calls;
    for(unsigned i=0;i<ARRAYSIZE(rows);i++){
        PROCESS_INFORMATION child={(HANDLE)1,(HANDLE)2,42,43},expected=child;
        if(rows[i].expected)ZeroMemory(&expected,sizeof(expected));
        ZeroMemory(calls,sizeof(*calls));
        calls->resume=rows[i].resume_result;
        calls->can_terminate=rows[i].can_terminate;
        calls->wait=rows[i].wait;
        SetLastError(ERROR_ACCESS_DENIED);
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(lib_win32_process_launch_commit(&child,rows[i].error,rows[i].resume)==rows[i].expected);
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(!memcmp(&expected,&child,sizeof(child)));
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(calls->resumes==(!rows[i].error && rows[i].resume));
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(calls->terminated==rows[i].expected);
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(calls->waits==!!rows[i].expected);
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(calls->timeout==(rows[i].can_terminate?5000:0));
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(calls->warnings==(rows[i].wait!=WAIT_OBJECT_0));
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(calls->process_closes==!!rows[i].expected);
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(calls->thread_closes==!!rows[i].expected);
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(!rows[i].expected || GetLastError()==rows[i].expected);
    }
cleanup:
    return result;
}
