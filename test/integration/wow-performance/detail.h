/* Diagnostic observer only. Keep the guest and the acceptance probe unchanged. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
static void detail_wait(void)
{
    LARGE_INTEGER due;
    due.QuadPart = -10000;
    HANDLE timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                         TIMER_MODIFY_STATE | SYNCHRONIZE);
    if (!timer || !SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE) ||
        WaitForSingleObject(timer, INFINITE) != WAIT_OBJECT_0) ExitProcess(94);
    CloseHandle(timer);
}
static void detail_sample(const char *phase, HANDLE process, DWORD thread, HWND dialog)
{
    DWORD handles;
    DWORD user = GetGuiResources(process, GR_USEROBJECTS);
    DWORD gdi = GetGuiResources(process, GR_GDIOBJECTS);
    if (!user || !gdi || !GetProcessHandleCount(process, &handles)) ExitProcess(95);
    printf("RESOURCES phase=%s user=%lu gdi=%lu handles=%lu\n",phase,user,gdi,handles);
    if (strcmp(phase,"observation_end")) return;
    GUITHREADINFO gui = {sizeof(gui)};
    if (!GetGUIThreadInfo(thread,&gui) || !IsChild(dialog,gui.hwndFocus)) ExitProcess(96);
    HWND initial = gui.hwndFocus;
    DWORD_PTR result;
    if (!SendMessageTimeoutW(dialog,WM_NEXTDLGCTL,0,0,SMTO_ABORTIFHUNG,2000,&result) ||
        !GetGUIThreadInfo(thread,&gui) || !IsChild(dialog,gui.hwndFocus) ||
        initial == gui.hwndFocus) ExitProcess(97);
    printf("FOCUS initial=%d next=%d\n",GetDlgCtrlID(initial),GetDlgCtrlID(gui.hwndFocus));
}
