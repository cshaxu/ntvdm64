#pragma once
#include <imm.h>
#pragma comment(lib,"imm32.lib")
/* Each case owns a fresh GUI thread and input queue on the suite desktop. */
static int focus_test(void);
static DWORD WINAPI run_focus_case(void *unused)
{
    WCHAR expected[64], actual[64];
    DWORD bytes, n=GetEnvironmentVariableW(L"NTVDM_SUITE_DESKTOP",expected,ARRAYSIZE(expected));
    (void)unused;
    if(!n || n>=ARRAYSIZE(expected) || wcsncmp(expected,L"NTVDMSuite-",11) ||
       !GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
           actual,sizeof(actual),&bytes) || wcscmp(actual,expected))return 2;
    /* Tab traversal and radio selection need USER focus only. Keep the
       host input method out of this private thread and its teardown. */
    if(!ImmDisableIME(0))return 2;
    puts("private_desktop=1");
    return focus_test();
}
static int on_focus_desktop(void)
{
    HANDLE ui=CreateThread(NULL,0,run_focus_case,NULL,0,NULL);
    DWORD code=2;
    if(!ui)return 2;
    if(WaitForSingleObject(ui,INFINITE)!=WAIT_OBJECT_0)ExitProcess(2);
    if(!GetExitCodeThread(ui,&code))code=2;
    return CloseHandle(ui) ? (int)code : 2;
}
