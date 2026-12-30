#include "worker_lifecycle.h"

/* Observe the real close in the child. Parent handle counts cannot see it. */
static BOOL ntvdm_exe_test_close_thread(HANDLE thread);
static BOOL ntvdm_exe_test_terminate(HANDLE process, UINT code);
enum { NTVDM_EXE_TEST_GRACE_MS = 500 };
static DWORD ntvdm_exe_test_join(HANDLE thread, DWORD timeout);
#define WaitForSingleObject ntvdm_exe_test_join
#define CloseHandle ntvdm_exe_test_close_thread
#define TerminateProcess ntvdm_exe_test_terminate
#include "worker-close.inc"
#undef WaitForSingleObject
#undef TerminateProcess
#undef CloseHandle
#include <stdio.h>
#include <stdlib.h>

static unsigned ntvdm_exe_test_checks,ntvdm_exe_test_failures;
#define NTVDM_EXE_TEST_CHECK(x) do {++ntvdm_exe_test_checks;if(!(x)){++ntvdm_exe_test_failures;printf("FAIL %u %s\n",__LINE__,#x);}} while(0)
static HANDLE ntvdm_exe_test_observed;
static unsigned ntvdm_exe_test_scenario;
static unsigned ntvdm_exe_test_closed_threads;
static unsigned ntvdm_exe_test_joins;

static DWORD ntvdm_exe_test_join(HANDLE thread, DWORD timeout)
{
    if (timeout != 5000u || timeout != COMMON_PROTOCOL_LIFECYCLE_GRACE_MS)
        ExitProcess(ERROR_INVALID_PARAMETER);
    /* Simulate expiry only after the real owner entered its blocking
     * handler. The production grace period and the thread state must agree. */
    if (ntvdm_exe_test_scenario == 2 &&
        WaitForSingleObject(ntvdm_exe_test_observed, NTVDM_EXE_TEST_GRACE_MS) != WAIT_OBJECT_0)
        ExitProcess(ERROR_INVALID_STATE);
    DWORD result = WaitForSingleObject(thread, ntvdm_exe_test_scenario == 2 ? 0 : NTVDM_EXE_TEST_GRACE_MS);
    if (result != (ntvdm_exe_test_scenario == 2 ? WAIT_TIMEOUT : WAIT_OBJECT_0))
        ExitProcess(ERROR_INVALID_STATE);
    ++ntvdm_exe_test_joins;
    return result;
}

static BOOL ntvdm_exe_test_close_thread(HANDLE thread)
{
    DWORD id = GetThreadId(thread);
    BOOL closed = CloseHandle(thread);
    if (!closed || !id || id != (DWORD)ntvdm_exe_lifecycle.exit_owner)
        ExitProcess(ERROR_INVALID_STATE);
    ++ntvdm_exe_test_closed_threads;
    return closed;
}

static BOOL ntvdm_exe_test_terminate(HANDLE process, UINT code)
{
    unsigned expected = ntvdm_exe_test_scenario <= 2 ? 1u : 0u;
    return TerminateProcess(process, ntvdm_exe_test_joins == expected &&
        ntvdm_exe_test_closed_threads == expected ? code : ERROR_INVALID_STATE);
}

UINT VdmExitCode;
int ntvdm_exe_session_thread_bind(ntvdm_exe_session *owner){return owner!=NULL;}
int session_thread_unbind(ntvdm_exe_session *owner){return owner!=NULL;}
BOOL CntrlHandler(ULONG type)
{
    if(type!=CTRL_CLOSE_EVENT || ntvdm_exe_lifecycle.exit_owner!=(LONG)GetCurrentThreadId())return FALSE;
    SetEvent(ntvdm_exe_test_observed);
    if(ntvdm_exe_test_scenario==2)Sleep(INFINITE);
    return TRUE;
}
VOID TerminateVDM(void)
{
    if(VdmExitCode==(ntvdm_exe_test_scenario==4 ? (UINT)ERROR_INVALID_HANDLE : 0u))SetEvent(ntvdm_exe_test_observed);
}
static DWORD ntvdm_exe_test_handle_count(void)
{
    DWORD count=0;
    NTVDM_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&count));
    return count;
}
/* Sample the parent after spawn, child exit and release of the parent's
 * event, thread and process handles. Defer logging until the final count. */
static struct { DWORD opened,exited,closed; } ntvdm_exe_test_handles[5];
static void ntvdm_exe_test_run_case(unsigned mode,DWORD expected,BOOL acknowledge)
{
    WCHAR image[MAX_PATH],command[MAX_PATH+96];
    SECURITY_ATTRIBUTES attributes={sizeof(attributes),NULL,TRUE};
    HANDLE closed=CreateEventW(&attributes,TRUE,FALSE,NULL);
    STARTUPINFOW startup={sizeof(startup)};
    PROCESS_INFORMATION process={0};DWORD result=0;
    DWORD length=GetModuleFileNameW(NULL,image,MAX_PATH);
    BOOL ready=closed && length && length<MAX_PATH;
    NTVDM_EXE_TEST_CHECK(ready);
    if(!ready)goto cleanup;
    swprintf_s(command,MAX_PATH+96,L"\"%s\" --close %u %Iu",image,mode,(ULONG_PTR)closed);
    NTVDM_EXE_TEST_CHECK(CreateProcessW(image,command,NULL,NULL,TRUE,DETACHED_PROCESS,NULL,NULL,&startup,&process));
    if(process.hProcess) {
        ntvdm_exe_test_handles[mode].opened=ntvdm_exe_test_handle_count();
        NTVDM_EXE_TEST_CHECK(WaitForSingleObject(process.hProcess,COMMON_PROTOCOL_LIFECYCLE_GRACE_MS+5000)==WAIT_OBJECT_0);
        NTVDM_EXE_TEST_CHECK(GetExitCodeProcess(process.hProcess,&result) && result==expected);
        NTVDM_EXE_TEST_CHECK(WaitForSingleObject(closed,0)==(acknowledge ? WAIT_OBJECT_0 : WAIT_TIMEOUT));
        if(result==STILL_ACTIVE) {
            NTVDM_EXE_TEST_CHECK(TerminateProcess(process.hProcess,ERROR_TIMEOUT));
            NTVDM_EXE_TEST_CHECK(WaitForSingleObject(process.hProcess,5000)==WAIT_OBJECT_0);
        }
        ntvdm_exe_test_handles[mode].exited=ntvdm_exe_test_handle_count();
        NTVDM_EXE_TEST_CHECK(CloseHandle(process.hThread));
        NTVDM_EXE_TEST_CHECK(CloseHandle(process.hProcess));
    }
cleanup:
    if(closed)NTVDM_EXE_TEST_CHECK(CloseHandle(closed));
    ntvdm_exe_test_handles[mode].closed=ntvdm_exe_test_handle_count();
    if(process.hProcess)
        NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_handles[mode].exited==ntvdm_exe_test_handles[mode].closed+3);
}
int wmain(int argc,WCHAR **argv)
{
    DWORD before,after;
    if(argc==4 && !wcscmp(argv[1],L"--close")) {
        static ntvdm_exe_session owner;
        ntvdm_exe_test_scenario=(unsigned)wcstoul(argv[2],NULL,10);
        ntvdm_exe_test_observed=(HANDLE)(ULONG_PTR)_wcstoui64(argv[3],NULL,10);
        if(ntvdm_exe_test_scenario==4)ntvdm_exe_service_lost(&owner);
        else if(ntvdm_exe_test_scenario==3)ntvdm_exe_worker_instruction(&owner);
        else ntvdm_exe_console_instruction(ntvdm_exe_test_scenario==1 ? NULL : &owner);
        return ERROR_INVALID_STATE;
    }
    ntvdm_exe_test_run_case(0,(DWORD)CONTROL_C_EXIT,TRUE);
    ntvdm_exe_test_run_case(1,(DWORD)CONTROL_C_EXIT,FALSE);
    ntvdm_exe_test_run_case(2,(DWORD)CONTROL_C_EXIT,TRUE);
    ntvdm_exe_test_run_case(3,ERROR_CANCELLED,TRUE);
    ntvdm_exe_test_run_case(4,ERROR_INVALID_HANDLE,TRUE);
    before=ntvdm_exe_test_handles[0].closed;
    after=ntvdm_exe_test_handles[4].closed;
    NTVDM_EXE_TEST_CHECK(after==before);
    for(unsigned i=0;i<ARRAYSIZE(ntvdm_exe_test_handles);++i)
        printf("parent handles mode=%u opened=%lu exited=%lu closed=%lu\n",i,
            ntvdm_exe_test_handles[i].opened,ntvdm_exe_test_handles[i].exited,ntvdm_exe_test_handles[i].closed);
    printf("handle-count before=%lu after=%lu\n",before,after);
    printf("%s worker shutdown: %u assertions, %u failures\n",ntvdm_exe_test_failures ? "FAIL" : "PASS",ntvdm_exe_test_checks,ntvdm_exe_test_failures);
    return ntvdm_exe_test_failures ? 1 : 0;
}
