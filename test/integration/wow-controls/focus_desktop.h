#pragma once
/* Bind before the first HWND. Exit the UI thread before closing its desktop. */
static int focus_test(void);
static DWORD WINAPI run_focus_case(void *desktop)
{
    if(!SetThreadDesktop(desktop))return 2;
    puts("private_desktop=1");
    return focus_test();
}
static int on_focus_desktop(void)
{
    char name[64];
    sprintf_s(name,sizeof(name),"WowFocus-%lu",GetCurrentProcessId());
    HDESK desk=CreateDesktopA(name,NULL,NULL,0,GENERIC_ALL,NULL);
    if(!desk)return 2;
    HANDLE ui=CreateThread(NULL,0,run_focus_case,desk,0,NULL);
    DWORD code=2;
    if(ui) {
        if(WaitForSingleObject(ui,INFINITE)!=WAIT_OBJECT_0)ExitProcess(2);
        if(!GetExitCodeThread(ui,&code))code=2;
        if(!CloseHandle(ui))code=2;
    }
    return CloseDesktop(desk) ? (int)code : 2;
}
