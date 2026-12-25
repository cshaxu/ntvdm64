#include <windows.h>
#include <stdio.h>
static HWND WINAPI ntvwm_exe_test_window(void);
static HWINEVENTHOOK WINAPI ntvwm_exe_test_hook(DWORD,DWORD,HMODULE,WINEVENTPROC,DWORD,DWORD,DWORD);
static BOOL WINAPI ntvwm_exe_test_free(void);
static BOOL WINAPI ntvwm_exe_test_is_window(HWND);
static BOOL WINAPI ntvwm_exe_test_post(HWND,UINT,WPARAM,LPARAM);
static DWORD WINAPI ntvwm_exe_test_wait(DWORD,const HANDLE *,DWORD,DWORD,DWORD);
static BOOL WINAPI ntvwm_exe_test_peek(MSG *,HWND,UINT,UINT,UINT);
static BOOL WINAPI ntvwm_exe_test_unhook(HWINEVENTHOOK);
#define GetConsoleWindow ntvwm_exe_test_window
#define SetWinEventHook ntvwm_exe_test_hook
#define FreeConsole ntvwm_exe_test_free
#define IsWindow ntvwm_exe_test_is_window
#define PostMessageW ntvwm_exe_test_post
#define MsgWaitForMultipleObjectsEx ntvwm_exe_test_wait
#define PeekMessageW ntvwm_exe_test_peek
#define UnhookWinEvent ntvwm_exe_test_unhook
#include "ntvwm-exe/console_state.c"
#undef GetConsoleWindow
#undef SetWinEventHook
#undef FreeConsole
#undef IsWindow
#undef PostMessageW
#undef MsgWaitForMultipleObjectsEx
#undef PeekMessageW
#undef UnhookWinEvent

static DWORD ntvwm_exe_test_mode,ntvwm_exe_test_detaches,ntvwm_exe_test_posts,ntvwm_exe_test_waits,ntvwm_exe_test_unhooks,ntvwm_exe_test_violations;
static BOOL ntvwm_exe_test_live,ntvwm_exe_test_quit;
static WINEVENTPROC ntvwm_exe_test_callback;
static HWND WINAPI ntvwm_exe_test_window(void) { return ntvwm_exe_test_mode==9 ? NULL : (HWND)1; }
static HWINEVENTHOOK WINAPI ntvwm_exe_test_hook(DWORD first,DWORD last,HMODULE module,
    WINEVENTPROC proc,DWORD pid,DWORD tid,DWORD flags)
{
    if(first!=EVENT_OBJECT_DESTROY || last!=first || module || pid || tid ||
        flags!=WINEVENT_OUTOFCONTEXT)++ntvwm_exe_test_violations;
    ntvwm_exe_test_callback=proc;
    if(ntvwm_exe_test_mode==1 || ntvwm_exe_test_mode==2){SetLastError(ntvwm_exe_test_mode==1 ? ERROR_ACCESS_DENIED : 0);return NULL;}
    return (HWINEVENTHOOK)2;
}
static BOOL WINAPI ntvwm_exe_test_unhook(HWINEVENTHOOK hook)
{ if(hook!=(HWINEVENTHOOK)2)++ntvwm_exe_test_violations;++ntvwm_exe_test_unhooks;return TRUE; }
static BOOL WINAPI ntvwm_exe_test_free(void)
{
    ++ntvwm_exe_test_detaches;
    if(ntvwm_exe_test_mode==3){SetLastError(ERROR_BUSY);return FALSE;}
    if(ntvwm_exe_test_mode==4)ntvwm_exe_test_live=FALSE;
    return TRUE;
}
static BOOL WINAPI ntvwm_exe_test_is_window(HWND window)
{ if(window!=(HWND)1)++ntvwm_exe_test_violations;return ntvwm_exe_test_live; }
static BOOL WINAPI ntvwm_exe_test_post(HWND window,UINT message,WPARAM wparam,LPARAM lparam)
{
    if(window!=(HWND)1 || message!=WM_CLOSE || wparam || lparam)++ntvwm_exe_test_violations;
    ++ntvwm_exe_test_posts;
    if(ntvwm_exe_test_mode==5 || ntvwm_exe_test_mode==6) {
        if(ntvwm_exe_test_mode==6)ntvwm_exe_test_live=FALSE;
        SetLastError(ERROR_ACCESS_DENIED);return FALSE;
    }
    return TRUE;
}
static DWORD WINAPI ntvwm_exe_test_wait(DWORD count,const HANDLE *handles,DWORD timeout,DWORD mask,DWORD flags)
{
    if(count || handles || timeout!=INFINITE || mask!=QS_ALLINPUT || flags!=MWMO_INPUTAVAILABLE)++ntvwm_exe_test_violations;
    ++ntvwm_exe_test_waits;
    if(ntvwm_exe_test_mode==7){SetLastError(ERROR_INVALID_HANDLE);return WAIT_FAILED;}
    if(ntvwm_exe_test_mode==8){ntvwm_exe_test_quit=TRUE;return WAIT_OBJECT_0;}
    if(ntvwm_exe_test_mode==10 && ntvwm_exe_test_waits==1) {
        ntvwm_exe_test_callback((HWINEVENTHOOK)2,EVENT_OBJECT_DESTROY,(HWND)3,OBJID_WINDOW,0,0,0);
        ntvwm_exe_test_callback((HWINEVENTHOOK)2,EVENT_OBJECT_DESTROY,(HWND)1,OBJID_CLIENT,0,0,0);
        ntvwm_exe_test_callback((HWINEVENTHOOK)2,EVENT_OBJECT_DESTROY,(HWND)1,OBJID_WINDOW,1,0,0);
    } else {
        ntvwm_exe_test_live=FALSE;
        ntvwm_exe_test_callback((HWINEVENTHOOK)2,EVENT_OBJECT_DESTROY,(HWND)1,OBJID_WINDOW,0,0,0);
    }
    return WAIT_OBJECT_0;
}
static BOOL WINAPI ntvwm_exe_test_peek(MSG *message,HWND window,UINT first,UINT last,UINT flags)
{
    (void)window;(void)first;(void)last;
    if(ntvwm_exe_test_quit && flags==PM_REMOVE){ntvwm_exe_test_quit=FALSE;ZeroMemory(message,sizeof(*message));message->message=WM_QUIT;message->wParam=17;return TRUE;}
    return FALSE;
}
int main(void)
{
    static const DWORD expected[]={0,ERROR_ACCESS_DENIED,ERROR_GEN_FAILURE,ERROR_BUSY,0,
        ERROR_ACCESS_DENIED,0,ERROR_INVALID_HANDLE,ERROR_OPERATION_ABORTED,ERROR_INVALID_HANDLE,0};
    ntvwm_exe_console_guard sentinel={0};DWORD result;MSG message;
    for(ntvwm_exe_test_mode=0;ntvwm_exe_test_mode<ARRAYSIZE(expected);++ntvwm_exe_test_mode) {
        ntvwm_exe_test_detaches=ntvwm_exe_test_posts=ntvwm_exe_test_waits=ntvwm_exe_test_unhooks=ntvwm_exe_test_violations=0;ntvwm_exe_test_live=TRUE;ntvwm_exe_test_quit=FALSE;
        ntvwm_exe_event_guard=&sentinel;
        result=ntvwm_exe_console_close();
        if(result!=expected[ntvwm_exe_test_mode] || ntvwm_exe_event_guard!=&sentinel || ntvwm_exe_test_violations ||
            ntvwm_exe_test_unhooks!=((ntvwm_exe_test_mode==1 || ntvwm_exe_test_mode==2 || ntvwm_exe_test_mode==9) ? 0u : 1u) ||
            ntvwm_exe_test_detaches!=((ntvwm_exe_test_mode==1 || ntvwm_exe_test_mode==2 || ntvwm_exe_test_mode==9) ? 0u : 1u) ||
            ntvwm_exe_test_posts!=((ntvwm_exe_test_mode==1 || ntvwm_exe_test_mode==2 || ntvwm_exe_test_mode==3 || ntvwm_exe_test_mode==4 || ntvwm_exe_test_mode==9) ? 0u : 1u) ||
            ntvwm_exe_test_waits!=((ntvwm_exe_test_mode==0 || ntvwm_exe_test_mode==7 || ntvwm_exe_test_mode==8) ? 1u : ntvwm_exe_test_mode==10 ? 2u : 0u)) {
            printf("FAIL mode=%lu result=%lu detach=%lu post=%lu wait=%lu unhook=%lu\n",
                ntvwm_exe_test_mode,result,ntvwm_exe_test_detaches,ntvwm_exe_test_posts,ntvwm_exe_test_waits,ntvwm_exe_test_unhooks);return 1;
        }
        if(ntvwm_exe_test_mode==8 && (!PeekMessageW(&message,NULL,WM_QUIT,WM_QUIT,PM_REMOVE) || message.wParam!=17))return 2;
    }
    ntvwm_exe_event_guard=NULL;
    puts("NTVWM-CLOSE-EVENTS PASS cases=11 failure-cleanup unrelated-event quit-preserved tls-restored");
    return 0;
}
