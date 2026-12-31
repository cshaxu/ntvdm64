/* Production registration and callout paths. Stand in only for guest
 * memory, the NTSRV startup receipt and the external timeout result. */
#include <stdio.h>
#include <windows.h>
#include <imm.h>
#pragma comment(lib,"imm32.lib")
#include "../../../src/compat/wow/wow_task_entry_interface.h"
#include "../../../src/compat/wow/wow_page_domain_interface.h"
#include "../../../src/compat/wow/wow_startup_report_interface.h"
#include "wow_runtime_entries.inc"
#include "../../../src/compat/wow/messages_interface.h"
#include "../../../src/compat/wow/destroy_interface.h"
#undef GetWindowThreadProcessId /* Probe a real, full HWND from CreateWindowW. */

static DWORD version, last_task, reports, bound;
static BOOL reject_first, fail_version;
static volatile LONG checks;
static BOOL showed, focused;
#define REQUIRE(x) do { InterlockedIncrement(&checks); if(!(x)){fprintf(stderr,"%s:%d %s error=%lu\n",__FILE__,__LINE__,#x,GetLastError());exit(1);} } while(0)

BOOL WINAPI wow_original_separate_launch(void){return FALSE;}
int __cdecl mvdm_softpc_wow_page_domain_client_desktop_ready(void){return TRUE;}
int __cdecl mvdm_softpc_wow_page_domain_set_expected_windows_version(ULONG v)
{
    if(fail_version){SetLastError(ERROR_WRITE_FAULT);return FALSE;}
    version=v;
    return TRUE;
}
DWORD WINAPI NtvdmReportWowStartup(ULONG request,USHORT task,BOOL bind)
{
    REQUIRE(!wow_user_runtime_current()->exclusive_held);
    last_task=request;
    if(bind){bound=task;return 0;}
    ++reports;
    if(!reject_first)return 0;
    reject_first=FALSE;
    return ERROR_RETRY;
}

static LRESULT CALLBACK unexpected_idle(int code,WPARAM wp,LPARAM lp)
{
    REQUIRE(FALSE);
    return 0;
}

static void queue_order(BOOL wide)
{
    MSG msg;
    DWORD id=GetCurrentThreadId();
    UINT sentinel=WM_APP+56+wide;
    unsigned seen=0;
    REQUIRE(wide?PostThreadMessageW(id,sentinel,123,0):PostThreadMessageA(id,sentinel,123,0));
    REQUIRE(PostThreadMessageW(id,WM_QUIT,41+wide,0));
    for(unsigned i=0;i<64;i++){
        BOOL status=compat_wow_get_msg(&msg,NULL,0,0);
        REQUIRE(status!=-1);
        if(!status){
            REQUIRE(seen==1&&msg.message==WM_QUIT&&msg.wParam==41u+wide);
            return;
        }
        if(msg.message==sentinel){REQUIRE(msg.wParam==123);++seen;}
        if(msg.hwnd)DispatchMessageA(&msg);
    }
    REQUIRE(FALSE);
}

static LRESULT CALLBACK receive(HWND w,UINT m,WPARAM wp,LPARAM lp)
{
    if(m==WM_APP+1){
        compat_wow_user_runtime_thread *t=wow_user_runtime_current();
        REQUIRE(t && !t->exclusive_held && t->call);
        REQUIRE(!wow_user_runtime_unbind(t));
        REQUIRE(compat_wow_user_enter_task(t));
        if(wp)REQUIRE(compat_wow_send_msg(w,m,0,lp)==117);
        REQUIRE(t->exclusive_held && t->runtime->owner_thread_id==GetCurrentThreadId());
        REQUIRE(wow_user_runtime_leave(t));
        SetLastError(0x1234);
        return 117;
    }
    if(m==WM_SHOWWINDOW && wp) showed=TRUE;
    if(m==WM_SETFOCUS) focused=TRUE;
    if(m==WM_DESTROY || m==WM_SHOWWINDOW || m==WM_SETFOCUS){
        compat_wow_user_runtime_thread *t=wow_user_runtime_current();
        REQUIRE(t&&!t->exclusive_held&&t->call);
    }
    if(m==WM_APP+2){DestroyWindow(w);return 116;}
    return DefWindowProcW(w,m,wp,lp);
}

static void cross_task(compat_wow_user_runtime_thread *,HWND);
static void callouts(compat_wow_user_runtime_thread *t)
{
    WNDCLASSW cls={0};
    cls.lpfnWndProc=receive;cls.hInstance=GetModuleHandleW(NULL);cls.lpszClassName=L"WOWRuntimeNested";
    REQUIRE(RegisterClassW(&cls));
    HWND w=CreateWindowW(cls.lpszClassName,NULL,0,0,0,0,0,HWND_MESSAGE,NULL,cls.hInstance,NULL);
    REQUIRE(w);
    for(int held=0;held<=1;held++){
        compat_wow_user_native_call a,b;
        if(held)REQUIRE(compat_wow_user_enter_task(t));
        REQUIRE(compat_wow_user_native_call_begin(&a));
        REQUIRE(compat_wow_user_native_call_begin(&b));
        REQUIRE(!compat_wow_user_native_call_end(&a)&&GetLastError()==ERROR_INVALID_STATE);
        REQUIRE(!wow_user_runtime_unbind(t));
        REQUIRE(compat_wow_user_native_call_end(&b)&&compat_wow_user_native_call_end(&a));
        REQUIRE(!compat_wow_user_native_call_end(&a));
        REQUIRE(compat_wow_send_msg(w,WM_APP+1,1,0)==117);
        REQUIRE(t->exclusive_held==held && !t->call);
        if(held)REQUIRE(wow_user_runtime_leave(t));
    }
    HWND popup=CreateWindowW(cls.lpszClassName,NULL,WS_POPUP,0,0,8,8,NULL,NULL,cls.hInstance,NULL);
    REQUIRE(popup&&compat_wow_user_enter_task(t));
    REQUIRE(!ShowWindow(popup,SW_SHOWNOACTIVATE));
    REQUIRE(showed&&IsWindowVisible(popup)&&t->exclusive_held&&!t->call);
    (void)SetFocus(popup);
    REQUIRE(focused&&GetFocus()==popup&&t->exclusive_held&&!t->call);
    REQUIRE(ShowWindow(popup,SW_HIDE));
    REQUIRE(DestroyWindow(popup)&&wow_user_runtime_leave(t));
    cross_task(t,w);
    for(int via_close=0;via_close<=2;via_close++){
        HWND other=CreateWindowW(cls.lpszClassName,NULL,0,0,0,0,0,HWND_MESSAGE,NULL,cls.hInstance,NULL);
        REQUIRE(other&&compat_wow_user_enter_task(t));
        if(via_close==2)REQUIRE(!DefFrameProc(other,NULL,WM_CLOSE,0,0));
        else if(via_close)REQUIRE(!DefWindowProc(other,WM_CLOSE,0,0));
        else REQUIRE(DestroyWindow(other));
        REQUIRE(!IsWindow(other)&&t->exclusive_held&&!t->call&&wow_user_runtime_leave(t));
    }
    REQUIRE(compat_wow_send_msg(w,WM_APP+2,0,0)==116&&!IsWindow(w));
    REQUIRE(!compat_wow_send_msg(w,WM_APP+1,0,0)&&GetLastError()==ERROR_INVALID_WINDOW_HANDLE);
    REQUIRE(UnregisterClassW(cls.lpszClassName,cls.hInstance));
}


typedef struct Peer {
    compat_wow_user_runtime *runtime;
    HWND window;
    HANDLE ready,go,done;
    DWORD id;
    compat_wow_user_native_call *foreign;
} Peer;

static LRESULT CALLBACK peer_proc(HWND w,UINT m,WPARAM wp,LPARAM lp)
{
    if(m==WM_NCCREATE)SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
    if(m<WM_APP||m>WM_APP+4)return DefWindowProcW(w,m,wp,lp);
    Peer *p=(Peer*)GetWindowLongPtrW(w,GWLP_USERDATA);
    REQUIRE(GetCurrentThreadId()==p->id);
    REQUIRE(InSendMessageEx(NULL)&ISMEX_SEND);
    if(m==WM_APP+1){
        REQUIRE(ReplyMessage(113));
        REQUIRE(InSendMessageEx(NULL)&ISMEX_REPLIED);
        REQUIRE(WaitForSingleObject(p->go,5000)==WAIT_OBJECT_0);
        SetEvent(p->done);
        return 777;
    }
    if(m==WM_APP+2){
        REQUIRE(ReplyMessage(115));
        SetEvent(p->ready);
        REQUIRE(WaitForSingleObject(p->go,5000)==WAIT_OBJECT_0);
        SetEvent(p->done);
        return 115;
    }
    if(m==WM_APP+3)ExitThread(0);
    if(m==WM_APP+4){SetEvent(p->done);return 121;}
    compat_wow_user_runtime_thread *t=wow_user_runtime_current();
    REQUIRE(t&&t->runtime==p->runtime&&!t->exclusive_held);
    REQUIRE(!compat_wow_user_native_call_end(p->foreign));
    REQUIRE(compat_wow_user_enter_task(t));
    REQUIRE(t->runtime->owner_thread_id==p->id);
    if(wp)REQUIRE(compat_wow_send_msg((HWND)wp,WM_APP+1,0,0)==117);
    REQUIRE(wow_user_runtime_leave(t));
    return 114;
}

static DWORD WINAPI pump(void *arg)
{
    if(!ImmDisableIME(0))return 1;
    Peer *p=arg;
    compat_wow_user_runtime_thread slot;
    REQUIRE(compat_wow_user_runtime_bind(&slot,p->runtime,NULL,NULL));
    p->id=GetCurrentThreadId();
    p->window=CreateWindowW(L"WowPeer16",NULL,0,0,0,0,0,HWND_MESSAGE,NULL,GetModuleHandleW(NULL),p);
    REQUIRE(p->window);
    SetEvent(p->ready);
    MSG msg;
    while(GetMessageW(&msg,NULL,0,0)>0)DispatchMessageW(&msg);
    REQUIRE(DestroyWindow(p->window));
    REQUIRE(wow_user_runtime_unbind(&slot));
    return 0;
}

/* A second registered task receives a send with a posted message and quit
 * already waiting. Sent-only dispatch must leave both in order for get_msg. */
static DWORD WINAPI sibling(void *arg)
{
    if(!ImmDisableIME(0))return 1;
    Peer *p=arg;
    compat_wow_user_runtime_thread slot;
    REQUIRE(compat_wow_user_runtime_bind(&slot,p->runtime,NULL,NULL));
    REQUIRE(compat_wow_init(0x300,0,0,NULL,NULL,8,0,MAXDWORD,0,0,0,0));
    REQUIRE(compat_wow_active()->head==slot.thread&&slot.thread->task==8&&version==0x300);
    REQUIRE(slot.thread->next&&slot.thread->next->task==7);
    REQUIRE(wow_user_runtime_leave(&slot));
    p->id=GetCurrentThreadId();
    p->window=CreateWindowW(L"WowPeer16",NULL,0,0,0,0,0,HWND_MESSAGE,NULL,GetModuleHandleW(NULL),p);
    REQUIRE(p->window);
    REQUIRE(PostThreadMessageW(p->id,WM_APP+57,123,0));
    REQUIRE(PostThreadMessageW(p->id,WM_QUIT,39,0));
    SetEvent(p->ready);
    MSG msg;
    REQUIRE(MsgWaitForMultipleObjectsEx(0,NULL,5000,QS_SENDMESSAGE,MWMO_INPUTAVAILABLE)==WAIT_OBJECT_0);
    REQUIRE(!PeekMessageW(&msg,NULL,0,0,PM_NOREMOVE|PM_QS_SENDMESSAGE));
    REQUIRE(WaitForSingleObject(p->done,0)==WAIT_OBJECT_0);
    REQUIRE(compat_wow_get_msg(&msg,(HWND)-1,0,0)>0&&msg.message==WM_APP+57&&msg.wParam==123);
    REQUIRE(compat_wow_get_msg(&msg,(HWND)-1,0,0)==0&&msg.message==WM_QUIT&&msg.wParam==39);
    REQUIRE(DestroyWindow(p->window));
    REQUIRE(compat_wow_leave(&slot)&&!wow_user_runtime_current());
    return 0;
}

static void task_pair(compat_wow_user_runtime_thread *t,HWND caller)
{
    Peer p={t->runtime};
    p.ready=CreateEventW(NULL,FALSE,FALSE,NULL);
    p.done=CreateEventW(NULL,FALSE,FALSE,NULL);
    REQUIRE(p.ready&&p.done);
    HANDLE h=CreateThread(NULL,0,sibling,&p,0,NULL);
    REQUIRE(h&&WaitForSingleObject(p.ready,5000)==WAIT_OBJECT_0);
    REQUIRE(PostThreadMessageW(GetCurrentThreadId(),WM_APP+57,87,0));
    REQUIRE(compat_wow_send_msg(p.window,WM_APP+4,0,0)==121);
    REQUIRE(WaitForSingleObject(h,5000)==WAIT_OBJECT_0&&!IsWindow(p.window));
    REQUIRE(compat_wow_user_enter_task(t)&&version==0x30a);
    REQUIRE(compat_wow_active()->head==t->thread&&!t->thread->next);
    MSG msg;
    REQUIRE(PeekMessageW(&msg,NULL,WM_APP+57,WM_APP+57,PM_REMOVE)&&msg.wParam==87);
    REQUIRE(compat_wow_send_msg(caller,WM_APP+1,0,0)==117);
    REQUIRE(wow_user_runtime_leave(t));
    CloseHandle(h);CloseHandle(p.ready);CloseHandle(p.done);
    puts("WOW_TASK_PAIR sent_only=1 quit=39 survivor=7");
}

/* The remote procedure remains blocked until the caller releases it.
 * Inject the external timeout only after the peer acknowledged dispatch. */
static LRESULT blocked_send(HWND w)
{
    DWORD_PTR value;
    REQUIRE(SendMessageTimeoutW(w,WM_APP+2,0,0,SMTO_ABORTIFHUNG,5000,&value)&&value==115);
    SetLastError(ERROR_TIMEOUT);
    return 0;
}

static LRESULT timeout_send(HWND w)
{
    COMPAT_WOW_NATIVE_RETURN(blocked_send(w),return 0,__FUNCTION__)
}

static int throwing(void)
{
    COMPAT_WOW_NATIVE_RETURN((RaiseException(0xe00000ab,0,0,NULL),1),return 0,__FUNCTION__)
}

static void cross_task(compat_wow_user_runtime_thread *t,HWND caller)
{
    WNDCLASSW wc={0};
    wc.lpfnWndProc=peer_proc;wc.hInstance=GetModuleHandleW(NULL);wc.lpszClassName=L"WowPeer16";
    REQUIRE(RegisterClassW(&wc));
    task_pair(t,caller);
    for(int held=0;held<=1;held++){
        Peer p={t->runtime};
        p.ready=CreateEventW(NULL,FALSE,FALSE,NULL);
        p.go=CreateEventW(NULL,FALSE,FALSE,NULL);
        p.done=CreateEventW(NULL,FALSE,FALSE,NULL);
        REQUIRE(p.ready&&p.go&&p.done);
        HANDLE h=CreateThread(NULL,0,pump,&p,0,NULL);
        REQUIRE(h&&WaitForSingleObject(p.ready,5000)==WAIT_OBJECT_0);
        REQUIRE(GetWindowThreadProcessId(p.window,NULL)==p.id);
        REQUIRE(compat_wow_user_enter_task(t));
        Task node={p.id,9,0x300};
        compat_wow_state *s=t->runtime->lifecycle;
        REQUIRE(compat_wow_join_input(&s->head,&node)&&compat_wow_join_input(&s->head,&node));
        REQUIRE(s->head==&node&&node.next==t->thread);
        REQUIRE(compat_wow_leave_input(&s->head,&node)&&s->head==t->thread&&!node.next);
        if(!held)REQUIRE(wow_user_runtime_leave(t));
        compat_wow_user_native_call outer;
        REQUIRE(compat_wow_user_native_call_begin(&outer));
        p.foreign=&outer;
        REQUIRE(PostThreadMessageW(GetCurrentThreadId(),WM_APP+33,87,0));
        REQUIRE(compat_wow_send_msg(p.window,WM_APP,(WPARAM)caller,0)==114);
        MSG msg;
        REQUIRE(PeekMessageW(&msg,NULL,WM_APP+33,WM_APP+33,PM_REMOVE)&&msg.wParam==87);
        REQUIRE(t->call==&outer&&compat_wow_user_native_call_end(&outer));
        REQUIRE(compat_wow_send_msg(p.window,WM_APP+1,0,0)==113);
        REQUIRE(WaitForSingleObject(p.done,0)==WAIT_TIMEOUT);
        SetEvent(p.go);
        REQUIRE(WaitForSingleObject(p.done,5000)==WAIT_OBJECT_0);
        SetLastError(0);
        REQUIRE(!timeout_send(p.window));
        DWORD err=GetLastError();
        REQUIRE(!err||err==ERROR_TIMEOUT);
        REQUIRE(WaitForSingleObject(p.ready,5000)==WAIT_OBJECT_0);
        REQUIRE(WaitForSingleObject(p.done,0)==WAIT_TIMEOUT);
        REQUIRE(!t->call&&t->exclusive_held==held);
        SetEvent(p.go);
        REQUIRE(WaitForSingleObject(p.done,5000)==WAIT_OBJECT_0);
        BOOL caught=FALSE;
        __try { throwing(); }
        __except(GetExceptionCode()==0xe00000ab?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=TRUE;}
        REQUIRE(caught&&!t->call&&t->exclusive_held==held);
        REQUIRE(!compat_wow_send_msg(p.window,WM_APP+3,0,0));
        REQUIRE(WaitForSingleObject(h,5000)==WAIT_OBJECT_0&&!IsWindow(p.window));
        REQUIRE(t->exclusive_held==held&&!t->call);
        if(held)REQUIRE(wow_user_runtime_leave(t));
        CloseHandle(h);CloseHandle(p.ready);CloseHandle(p.go);CloseHandle(p.done);
    }
    REQUIRE(UnregisterClassW(wc.lpszClassName,wc.hInstance));
}

int main(void)
{
    compat_wow_user_runtime runtime={0};
    compat_wow_user_runtime_thread thread;
    compat_wow_state *state=LocalAlloc(LPTR,sizeof(compat_wow_state));
    REQUIRE(state);
    REQUIRE(ImmDisableIME(0));
    runtime.lifecycle=state;
    REQUIRE(compat_wow_user_runtime_bind(&thread,&runtime,NULL,NULL));
    fail_version=TRUE;
    REQUIRE(!compat_wow_init(0x30a,0,0,NULL,NULL,7,0,43,0,0,0,0));
    REQUIRE(!thread.thread&&!thread.exclusive_held&&!state->head&&!reports);
    fail_version=FALSE;
    reject_first=TRUE;
    REQUIRE(!compat_wow_init(0x30a,0,0,NULL,NULL,7,0,43,0,0,0,0)&&GetLastError()==ERROR_RETRY);
    REQUIRE(reports==1&&!bound&&last_task==43&&!thread.exclusive_held);
    REQUIRE(!compat_wow_init(0x30a,0,0,NULL,NULL,7,0,44,0,0,0,0));
    REQUIRE(compat_wow_init(0x30a,0,0,NULL,NULL,7,0,43,0,0,0,0));
    REQUIRE(reports==2&&bound==7&&thread.exclusive_held&&version==0x30a);
    REQUIRE(!compat_wow_dispose(state)&&GetLastError()==ERROR_BUSY);
    REQUIRE(!wow_user_runtime_unbind(&thread));
    /* Pending input and WM_QUIT take precedence over cooperative idle. */
    thread.thread->idle=unexpected_idle;
    queue_order(FALSE);queue_order(TRUE);
    thread.thread->idle=NULL;
    REQUIRE(wow_user_runtime_leave(&thread));
    callouts(&thread);
    REQUIRE(compat_wow_leave(&thread)&&!wow_user_runtime_current()&&!state->head);
    REQUIRE(compat_wow_dispose(state));
    printf("WOW_HOST_TASK checks=%u reports=%lu task=%lu version=%lu\n",checks,reports,bound,version);
    return 0;
}
