#include <windows.h>
#include <stdio.h>
#include "../../../src/compat/wow/task_input_interface.h"
#include "compat/wow/wow_user_session_binding_interface.h"
static unsigned errors,observed;
#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr,"FAIL line=%d error=%lu\n",__LINE__,GetLastError()); } } while (0)
static DWORD WINAPI competitor(void *arg)
{
    compat_wow_user_runtime_thread slot;
    if(!compat_wow_user_runtime_bind(&slot,arg,NULL,NULL))return 2;
    BOOL acquired=TryAcquireSRWLockExclusive(&slot.runtime->lock);
    if(acquired)ReleaseSRWLockExclusive(&slot.runtime->lock);
    return wow_user_runtime_unbind(&slot)?acquired:2;
}
static void probe(compat_wow_user_runtime *runtime,BOOL expected)
{
    HANDLE thread=CreateThread(NULL,0,competitor,runtime,0,NULL);
    DWORD result;
    CHECK(thread && WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(thread,&result) && result==expected);
    CHECK(CloseHandle(thread));
}
static BOOL observed_leave_input(Task **head,Task *node)
{
    compat_wow_user_runtime_thread *t=wow_user_runtime_current();
    CHECK(t && t->exclusive_held && t->runtime->owner_thread_id==GetCurrentThreadId());
    CHECK(*head==node && t->thread==node);
    probe(t->runtime,FALSE);
    ++observed;
    return compat_wow_leave_input(head,node);
}
/* Observe the exact point at which production unlinks the task. */
#define compat_wow_leave_input observed_leave_input
#include "wowuserp.h"
#include "wow_retirement_state.inc"
#include "wow_retirement.inc"
int __cdecl main(void)
{
    compat_wow_user_runtime runtime={0};
    compat_wow_state state={0};
    runtime.lifecycle=&state;
    for(int held=0;held<2;held++){
        compat_wow_user_runtime_thread slot;
        Task task={GetCurrentThreadId(),17,0x300,NULL};
        state.head=&task;
        CHECK(compat_wow_user_runtime_bind(&slot,&runtime,&task,NULL));
        if(held)CHECK(wow_user_runtime_enter(&slot));
        CHECK(compat_wow_leave(&slot));
        CHECK(!state.head && !wow_user_runtime_current() && !runtime.owner_thread_id);
        probe(&runtime,TRUE);
    }
    CHECK(observed==2);
    fprintf(stderr,"WOW_RETIREMENT_LOCK errors=%u competitor_excluded=%u\n",errors,observed);
    return !!errors;
}
