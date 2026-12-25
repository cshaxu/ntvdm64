#include "worker-close.inc"
#include <stdio.h>
#include <stdlib.h>

static unsigned ntvdm_exe_test_checks,ntvdm_exe_test_failures;
#define NTVDM_EXE_TEST_CHECK(x) do {++ntvdm_exe_test_checks;if(!(x)){++ntvdm_exe_test_failures;printf("FAIL %u %s\n",__LINE__,#x);}} while(0)
static HANDLE ntvdm_exe_test_observed;
static unsigned ntvdm_exe_test_scenario;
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
static void ntvdm_exe_test_run_case(unsigned mode,DWORD expected,BOOL acknowledge)
{
    WCHAR image[MAX_PATH],command[MAX_PATH+96];
    SECURITY_ATTRIBUTES attributes={sizeof(attributes),NULL,TRUE};
    HANDLE closed=CreateEventW(&attributes,TRUE,FALSE,NULL);
    STARTUPINFOW startup={sizeof(startup)};
    PROCESS_INFORMATION process={0};DWORD result=0;ULONGLONG start=GetTickCount64();
    NTVDM_EXE_TEST_CHECK(closed && GetModuleFileNameW(NULL,image,MAX_PATH));
    swprintf_s(command,MAX_PATH+96,L"\"%s\" --close %u %Iu",image,mode,(ULONG_PTR)closed);
    NTVDM_EXE_TEST_CHECK(CreateProcessW(image,command,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,NULL,&startup,&process));
    if(process.hProcess) {
        NTVDM_EXE_TEST_CHECK(WaitForSingleObject(process.hProcess,COMMON_PROTOCOL_LIFECYCLE_GRACE_MS+5000)==WAIT_OBJECT_0);
        if(mode==2)NTVDM_EXE_TEST_CHECK(GetTickCount64()-start>=COMMON_PROTOCOL_LIFECYCLE_GRACE_MS-50);
        NTVDM_EXE_TEST_CHECK(GetExitCodeProcess(process.hProcess,&result) && result==expected);
        NTVDM_EXE_TEST_CHECK(WaitForSingleObject(closed,0)==(acknowledge ? WAIT_OBJECT_0 : WAIT_TIMEOUT));
        if(result==STILL_ACTIVE)TerminateProcess(process.hProcess,ERROR_TIMEOUT);
        CloseHandle(process.hThread);CloseHandle(process.hProcess);
    }
    CloseHandle(closed);
}
int wmain(int argc,WCHAR **argv)
{
    DWORD before=0,after=0;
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
    NTVDM_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    ntvdm_exe_test_run_case(1,(DWORD)CONTROL_C_EXIT,FALSE);
    ntvdm_exe_test_run_case(2,(DWORD)CONTROL_C_EXIT,TRUE);
    ntvdm_exe_test_run_case(3,ERROR_CANCELLED,TRUE);
    ntvdm_exe_test_run_case(4,ERROR_INVALID_HANDLE,TRUE);
    NTVDM_EXE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && after==before);
    printf("handle-count before=%lu after=%lu\n",before,after);
    printf("%s worker shutdown: %u assertions, %u failures\n",ntvdm_exe_test_failures ? "FAIL" : "PASS",ntvdm_exe_test_checks,ntvdm_exe_test_failures);
    return ntvdm_exe_test_failures ? 1 : 0;
}
