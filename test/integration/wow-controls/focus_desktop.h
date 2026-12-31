#pragma once
#include <imm.h>
#pragma comment(lib,"imm32.lib")
/* Each focus probe owns the primary thread and input queue of its private process. */
static int focus_test(void);
static int on_focus_desktop(void)
{
    WCHAR expected[64], actual[64];
    DWORD bytes, n=GetEnvironmentVariableW(L"NTVDM_SUITE_DESKTOP",expected,ARRAYSIZE(expected));
    if(!n || n>=ARRAYSIZE(expected) || wcsncmp(expected,L"NTVDMSuite-",11) ||
       !GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
           actual,sizeof(actual),&bytes) || wcscmp(actual,expected))return 2;
    /* Tab traversal and radio selection need USER focus only. Keep the
       host input method out of this private thread and its teardown. */
    if(!ImmDisableIME(0))return 2;
    puts("private_desktop=1");
    return focus_test();
}
