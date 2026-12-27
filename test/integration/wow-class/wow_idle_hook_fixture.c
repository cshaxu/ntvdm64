#include "precomp.h"
#include <stdio.h>
#include "../../../src/compat/wow/wow_user_session_binding_interface.h"
static BOOL separate;
#define fSeparateWow separate
static PTD fixture_task;
#undef CURRENTPTD
#define CURRENTPTD() fixture_task
LRESULT CALLBACK WK32ForegroundIdleHook(int,WPARAM,LPARAM);
#define CHECK(x) do{if(!(x)){fprintf(stderr,"failed %d\n",__LINE__);exit(1);}}while(0)
static unsigned async_calls;
DWORD WWS32TlsSlot=TLS_OUT_OF_INDEXES;
VOID WWS32CancelAsyncRequestsForTask(DWORD serial){CHECK(serial==0x447338);++async_calls;}
#include "task-owner.inc"
#include "set-idle.inc"
static compat_wow_user_runtime_thread binding;
static unsigned frees;
compat_wow_user_runtime_thread *WINAPI wow_user_runtime_current(void){return &binding;}
VOID WINAPI WowOriginalFreeTask(PVOID task)
{
    CHECK(task==fixture_task&&binding.resource_cleanup_live);
    CHECK(async_calls==1);
    PTD ptd=task;
#include "free-idle.inc"
    ++frees;
}
#include "free-task.inc"
LRESULT CALLBACK WK32ForegroundIdleHook(int code,WPARAM p,LPARAM l)
{
    return CallNextHookEx(NULL,code,p,l);
}
int __cdecl main(int argc,char **argv)
{
    TD td={0};
    WINSOCK_THREAD_DATA data={0};
    BOOL logic_only=argc==2&&!strcmp(argv[1],"--logic-only");
    wow_original_task_retire_async();CHECK(!async_calls);
    WWS32TlsSlot=TlsAlloc();CHECK(WWS32TlsSlot!=TLS_OUT_OF_INDEXES);
    data.ThreadSerialNumber=0x447338;
    CHECK(TlsSetValue(WWS32TlsSlot,&data));
    CHECK(!wow_original_separate_launch());
    fixture_task=&td;
    W32FreeTask(&td);
    CHECK(frees==1&&async_calls==1&&!binding.resource_cleanup_live);
    CHECK(TlsSetValue(WWS32TlsSlot,NULL));
    binding.resource_cleanup_live=TRUE;
    W32FreeTask(&td);
    CHECK(frees==2&&async_calls==1&&binding.resource_cleanup_live);
    CHECK(TlsFree(WWS32TlsSlot));WWS32TlsSlot=TLS_OUT_OF_INDEXES;
    CHECK(!wow_original_separate_launch());
    fSeparateWow=TRUE;td.VDMInfoiTaskID=-1;
    CHECK(!wow_original_separate_launch());td.VDMInfoiTaskID=123;CHECK(wow_original_separate_launch());
    Task task={0};
    binding.thread=&task;
    if(logic_only)td.hIdleHook=(HHOOK)1;
    CHECK(!WK32WowSetIdleHook(NULL)&&td.hIdleHook);
    CHECK(logic_only?!task.idle:task.idle==WK32ForegroundIdleHook);
    HHOOK installed=td.hIdleHook;
    CHECK(!WK32WowSetIdleHook(NULL)&&td.hIdleHook==installed);
    if(!logic_only){
        W32FreeTask(&td);
        CHECK(!task.idle && !td.hIdleHook && !UnhookWindowsHookEx(installed) && GetLastError()==ERROR_INVALID_HOOK_HANDLE);
        CHECK(!WK32WowSetIdleHook(NULL)&&td.hIdleHook&&task.idle==WK32ForegroundIdleHook);
        W32FreeTask(&td);
        CHECK(!task.idle&&!td.hIdleHook);
    }
    printf("WOW_IDLE_REGISTRATION errors=0 task_cleanup=1 async_retire=1 native=%u\n",!logic_only);
    return 0;
}
