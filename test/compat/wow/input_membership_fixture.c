#include <windows.h>
#include <stdio.h>
static int compat_wow_test_links[5][5],compat_wow_test_calls,compat_wow_test_fail;
static BOOL WINAPI compat_wow_test_attach(DWORD first,DWORD second,BOOL add)
{
    if(++compat_wow_test_calls==compat_wow_test_fail){SetLastError(ERROR_ACCESS_DENIED);return FALSE;}
    /* During a middle removal the bypass must exist before either detach. */
    if(!add && (first==3 && second==2 || first==2 && second==1) && !compat_wow_test_links[3][1]){
        SetLastError(ERROR_INVALID_STATE);
        return FALSE;
    }
    compat_wow_test_links[first][second]+=add?1:-1;
    return TRUE;
}
#define AttachThreadInput compat_wow_test_attach
#include "../../../src/compat/wow/task_input_interface.h"
__declspec(noreturn) void WINAPI compat_wow_user_native_call_failed(const char *why,DWORD e)
{ (void)why;ExitProcess(e); }
#define COMPAT_WOW_TEST_CHECK(x) do{if(!(x)){printf("failed line=%d\n",__LINE__);return 1;}}while(0)
#include "compat/wow/wow_user_session_binding_interface.h"
#include "compat/xp-abi/wowuserp.h"
#include "wow_retirement_state.inc"

static compat_wow_user_runtime_thread *compat_wow_test_owner;
static DWORD compat_wow_test_result,compat_wow_test_waits,compat_wow_test_idle_calls,compat_wow_test_waiter;
compat_wow_user_runtime_thread *WINAPI wow_user_runtime_current(void){return compat_wow_test_owner;}
void WINAPI compat_wow_user_retirement_trace(const char *phase,DWORD task,DWORD code)
{
    if(!strcmp(phase,"idle-dispatch")&&!code)compat_wow_test_waiter=task;
}
static DWORD compat_wow_test_peek(DWORD count,const HANDLE *handles,DWORD ms,DWORD mask,DWORD flags)
{
    ++compat_wow_test_waits;
    SetLastError(ERROR_BUSY);
    return count||handles||ms||mask!=QS_ALLINPUT||flags!=MWMO_INPUTAVAILABLE?WAIT_FAILED:compat_wow_test_result;
}
static LRESULT CALLBACK compat_wow_test_idle(int code,WPARAM wp,LPARAM lp)
{
    if(code==HC_ACTION&&!wp&&!lp)++compat_wow_test_idle_calls;
    SetLastError(ERROR_CANCELLED);
    return 0;
}
#define MsgWaitForMultipleObjectsEx compat_wow_test_peek
#include "wow_idle.inc"

static int compat_wow_test_before_wait(Task *head)
{
    compat_wow_state state={0};
    compat_wow_user_runtime runtime={0};
    compat_wow_user_runtime_thread thread={0};
    runtime.lifecycle=&state;
    state.head=head;
    thread.runtime=&runtime;
    Task *waiting=head->next;
    thread.thread=waiting;
    waiting->task=42;
    compat_wow_test_owner=&thread;
    head->idle=waiting->next->idle=compat_wow_test_idle;
    compat_wow_idle_before_wait();
    thread.exclusive_held=thread.resource_cleanup_live=TRUE;
    compat_wow_idle_before_wait();
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_waits);
    thread.resource_cleanup_live=FALSE;
    SetLastError(ERROR_ALREADY_EXISTS);
    compat_wow_test_result=WAIT_OBJECT_0;
    compat_wow_idle_before_wait();
    COMPAT_WOW_TEST_CHECK(GetLastError()==ERROR_ALREADY_EXISTS && compat_wow_test_waits==1 && !compat_wow_test_idle_calls);
    compat_wow_test_result=WAIT_TIMEOUT;
    compat_wow_idle_before_wait();
    COMPAT_WOW_TEST_CHECK(GetLastError()==ERROR_ALREADY_EXISTS && compat_wow_test_waits==2 &&
                          compat_wow_test_idle_calls==1 && compat_wow_test_waiter==42);
    compat_wow_test_owner=NULL;
    return 0;
}
int __cdecl main(void)
{
    Task a={1},b={2},c={3},other={4},*head=NULL,*foreign=NULL;
    COMPAT_WOW_TEST_CHECK(compat_wow_join_input(&head,&a)&&compat_wow_join_input(&foreign,&other)&&!compat_wow_test_calls);
    compat_wow_test_fail=1;
    COMPAT_WOW_TEST_CHECK(!compat_wow_join_input(&head,&b)&&head==&a&&!b.next&&!compat_wow_test_links[2][1]);
    COMPAT_WOW_TEST_CHECK(compat_wow_join_input(&head,&b)&&compat_wow_join_input(&head,&c)&&compat_wow_test_links[2][1]&&compat_wow_test_links[3][2]);
    COMPAT_WOW_TEST_CHECK(compat_wow_join_input(&head,&b)&&compat_wow_test_calls==3);
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_before_wait(head));
    compat_wow_test_fail=4;
    COMPAT_WOW_TEST_CHECK(!compat_wow_leave_input(&head,&b)&&c.next==&b&&b.next==&a&&compat_wow_test_links[2][1]&&compat_wow_test_links[3][2]);
    COMPAT_WOW_TEST_CHECK(compat_wow_leave_input(&head,&b)&&c.next==&a&&compat_wow_test_links[3][1]&&!compat_wow_test_links[2][1]&&!compat_wow_test_links[3][2]);
    COMPAT_WOW_TEST_CHECK(compat_wow_join_input(&head,&b)&&compat_wow_test_links[2][3]);
    COMPAT_WOW_TEST_CHECK(compat_wow_leave_input(&head,&a)&&compat_wow_leave_input(&head,&b)&&compat_wow_leave_input(&head,&c));
    COMPAT_WOW_TEST_CHECK(!head&&!compat_wow_test_links[2][3]&&!compat_wow_test_links[3][1]&&foreign==&other);
    puts("WOW_INPUT_MEMBERSHIP errors=0 idempotent=1 rollback=1 rejoin=1");
    return 0;
}
