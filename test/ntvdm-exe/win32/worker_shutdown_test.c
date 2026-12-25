#include "worker-close.inc"
#include <stdio.h>
#include <stdlib.h>

static unsigned checks,failures;
#define CHECK(x) do {++checks;if(!(x)){++failures;printf("FAIL %u %s\n",__LINE__,#x);}} while(0)
static HANDLE observed;
static unsigned scenario;
UINT VdmExitCode;
int session_thread_bind(session *owner){return owner!=NULL;}
int session_thread_unbind(session *owner){return owner!=NULL;}
BOOL CntrlHandler(ULONG type)
{
    if(type!=CTRL_CLOSE_EVENT || lifecycle.exit_owner!=(LONG)GetCurrentThreadId())return FALSE;
    SetEvent(observed);
    if(scenario==2)Sleep(INFINITE);
    return TRUE;
}
VOID TerminateVDM(void)
{
    if(VdmExitCode==(scenario==4 ? (UINT)ERROR_INVALID_HANDLE : 0u))SetEvent(observed);
}
static void run_case(unsigned mode,DWORD expected,BOOL acknowledge)
{
    WCHAR image[MAX_PATH],command[MAX_PATH+96];
    SECURITY_ATTRIBUTES attributes={sizeof(attributes),NULL,TRUE};
    HANDLE closed=CreateEventW(&attributes,TRUE,FALSE,NULL);
    STARTUPINFOW startup={sizeof(startup)};
    PROCESS_INFORMATION process={0};DWORD result=0;ULONGLONG start=GetTickCount64();
    CHECK(closed && GetModuleFileNameW(NULL,image,MAX_PATH));
    swprintf_s(command,MAX_PATH+96,L"\"%s\" --close %u %Iu",image,mode,(ULONG_PTR)closed);
    CHECK(CreateProcessW(image,command,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,NULL,&startup,&process));
    if(process.hProcess) {
        CHECK(WaitForSingleObject(process.hProcess,COMMON_PROTOCOL_LIFECYCLE_GRACE_MS+5000)==WAIT_OBJECT_0);
        if(mode==2)CHECK(GetTickCount64()-start>=COMMON_PROTOCOL_LIFECYCLE_GRACE_MS-50);
        CHECK(GetExitCodeProcess(process.hProcess,&result) && result==expected);
        CHECK(WaitForSingleObject(closed,0)==(acknowledge ? WAIT_OBJECT_0 : WAIT_TIMEOUT));
        if(result==STILL_ACTIVE)TerminateProcess(process.hProcess,ERROR_TIMEOUT);
        CloseHandle(process.hThread);CloseHandle(process.hProcess);
    }
    CloseHandle(closed);
}
int wmain(int argc,WCHAR **argv)
{
    DWORD before=0,after=0;
    if(argc==4 && !wcscmp(argv[1],L"--close")) {
        static session owner;
        scenario=(unsigned)wcstoul(argv[2],NULL,10);
        observed=(HANDLE)(ULONG_PTR)_wcstoui64(argv[3],NULL,10);
        if(scenario==4)service_lost(&owner);
        else if(scenario==3)worker_instruction(&owner);
        else console_instruction(scenario==1 ? NULL : &owner);
        return ERROR_INVALID_STATE;
    }
    run_case(0,(DWORD)CONTROL_C_EXIT,TRUE);
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    run_case(1,(DWORD)CONTROL_C_EXIT,FALSE);
    run_case(2,(DWORD)CONTROL_C_EXIT,TRUE);
    run_case(3,ERROR_CANCELLED,TRUE);
    run_case(4,ERROR_INVALID_HANDLE,TRUE);
    CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && after==before);
    printf("handle-count before=%lu after=%lu\n",before,after);
    printf("%s worker shutdown: %u assertions, %u failures\n",failures ? "FAIL" : "PASS",checks,failures);
    return failures ? 1 : 0;
}
