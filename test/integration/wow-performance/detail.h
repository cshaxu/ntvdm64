/* Diagnostic observer only. Keep the guest and the acceptance probe unchanged. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
static char opening[16];
static BOOL disabled, created, first_button;
static void timeline_event(const char *, HWND, DWORD);
static void sample_worker_pc(DWORD,DWORD,const char *);
static void detail_wait(void);
/* Require quiescence on both sides of a posted wakeup on the actual game thread. */
static void detail_settled(HWND main,DWORD pid,DWORD thread)
{
    HANDLE ui=OpenThread(THREAD_QUERY_LIMITED_INFORMATION,FALSE,thread);
    ULONGLONG previous,current,wake=0,end=GetTickCount64()+10000;
    unsigned quiet=0;
    BOOL posted=FALSE;
    if (!ui || GetProcessIdOfThread(ui)!=pid || !QueryThreadCycleTime(ui,&previous)) ExitProcess(99);
    do {
        detail_wait();
        if (!QueryThreadCycleTime(ui,&current)) ExitProcess(99);
        quiet=current==previous ? quiet+1 : 0;
        previous=current;
        if (quiet<3) continue;
        if (GetWindowThreadProcessId(main,NULL)!=thread) ExitProcess(99);
        if (!posted) {
            wake=current;
            if (!PostMessageW(main,WM_NULL,0,0)) ExitProcess(99);
            posted=TRUE;
        } else if (current>wake) {
            CloseHandle(ui);
            timeline_event("main_settled",main,pid);
            printf("SETTLED wake_cycles=%llu idle_cycles=%llu\n",wake,current);
            return;
        }
    } while (GetTickCount64()<end);
    ExitProcess(99);
}
static void detail_before(HWND main,DWORD pid,DWORD thread)
{
    static BOOL initial=TRUE;
    if (!initial) return;
    initial=FALSE;
    if (!strcmp(opening,"settled")) detail_settled(main,pid,thread);
    /* Vary arrival independently of guest behavior. Samples are diagnostic only. */
    if (!strcmp(opening,"delay")) Sleep(600);
    if (!strcmp(opening,"pre")) {
        ULONGLONG end=GetTickCount64()+600;
        timeline_event("before_samples",main,pid);
        do {
            sample_worker_pc(thread,pid,"pre");
            detail_wait();
        } while (GetTickCount64()<end);
    }
}
static void detail_window(HWND window, HWND main, DWORD pid)
{
    WCHAR cls[32];
    if (!opening[0] || first_button || GetWindowThreadProcessId(window,NULL) != GetWindowThreadProcessId(main,NULL)
        || !GetClassNameW(window,cls,32) || wcscmp(cls,L"#32770")) return;
    if (!created) timeline_event("dialog_found",window,pid);
    created=TRUE;
    if (GetDlgItem(window,IDOK)) {
        first_button=TRUE;
        timeline_event("ok_found",window,pid);
    }
}
static BOOL CALLBACK detail_count(HWND w, LPARAM count)
{
    if (IsWindowVisible(w)) ++*(int *)count;
    return TRUE;
}
static void detail_ready(HWND w,DWORD pid)
{
    int children=0;
    timeline_event("dialog_responsive",w,pid);
    EnumChildWindows(w,detail_count,(LPARAM)&children);
    printf("OPENING children=%d\n",children);
    if (children!=13) ExitProcess(98);
}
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
    if (!strcmp(phase,"main_responsive")) {
        GetEnvironmentVariableA("RESEARCH_OPENING",opening,sizeof(opening));
        disabled=created=first_button=FALSE;
    }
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
