#include "precomp.h"
#include "wow_hook_callback.h"
#include <stdio.h>
PTD gptdTaskHead;
CRITICAL_SECTION gcsWOW;
static BOOL separate;
#define fSeparateWow separate
static PTD fixture_task;
#undef CURRENTPTD
#define CURRENTPTD() fixture_task
#include "task-owner.inc"
#include "idle.inc"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"failed %d\n",__LINE__);exit(1);}}while(0)
static unsigned async_calls;
DWORD WWS32TlsSlot=TLS_OUT_OF_INDEXES;
VOID WWS32CancelAsyncRequestsForTask(DWORD serial){CHECK(serial==0x447338);++async_calls;}
#include "task-cleanup-owner.inc"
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
    wow_original_task_retire_async();CHECK(async_calls==1);
    CHECK(TlsSetValue(WWS32TlsSlot,NULL));wow_original_task_retire_async();CHECK(async_calls==1);
    CHECK(TlsFree(WWS32TlsSlot));WWS32TlsSlot=TLS_OUT_OF_INDEXES;
    InitializeCriticalSection(&gcsWOW);
    CHECK(!wow_original_idle_registered());
    gptdTaskHead=fixture_task=&td;
    td.htask16=0x1234;td.dwThreadID=GetCurrentThreadId();
    SetLastError(0x447337);
    CHECK(wow_original_task_cleanup_uninitialized(0x1234)&&GetLastError()==0x447337);
    CHECK(!wow_original_task_cleanup_uninitialized(0x1235)&&!wow_original_task_cleanup_uninitialized(0x11234));
    fixture_task=NULL;CHECK(!wow_original_task_cleanup_uninitialized(0x1234));fixture_task=&td;
    td.dwThreadID++;CHECK(!wow_original_task_cleanup_uninitialized(0x1234));td.dwThreadID--;
    td.hThread=GetCurrentThread();CHECK(!wow_original_task_cleanup_uninitialized(0x1234));
    CHECK(!wow_original_idle_registered());
    td.hIdleHook=logic_only?(HHOOK)1:wow_user_idle_hook_for_current();
    CHECK(td.hIdleHook&&wow_original_idle_registered());
    if(!logic_only)CHECK(UnhookWindowsHookEx(td.hIdleHook));
    td.hIdleHook=NULL;CHECK(!wow_original_idle_registered());
    fSeparateWow=TRUE;td.VDMInfoiTaskID=-1;
    CHECK(!wow_original_separate_launch());td.VDMInfoiTaskID=123;CHECK(wow_original_separate_launch());
    gptdTaskHead=NULL;td.hThread=NULL;CHECK(!wow_original_task_cleanup_uninitialized(0x1234));
    DeleteCriticalSection(&gcsWOW);
    printf("WOW_IDLE_REGISTRATION errors=0 task_cleanup=1 async_retire=1 native=%u\n",!logic_only);
    return 0;
}
