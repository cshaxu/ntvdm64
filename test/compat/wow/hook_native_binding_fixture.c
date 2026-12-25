#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

/* Argument-boundary unit fixture only. Real USER16/Hook execution is a
 * separate mandatory group; this seam never implements a native hook. */
static HINSTANCE compat_wow_test_observed_module;
static DWORD compat_wow_test_observed_thread, compat_wow_test_observed_entry_error;
static HOOKPROC compat_wow_test_observed_callback;
static int compat_wow_test_observed_kind;
static unsigned compat_wow_test_calls, compat_wow_test_errors;
static HHOOK WINAPI compat_wow_test_observed_native_registration(int kind, HOOKPROC compat_wow_test_callback,
    HINSTANCE module, DWORD thread)
{
    compat_wow_test_observed_kind=kind;compat_wow_test_observed_callback=compat_wow_test_callback;compat_wow_test_observed_module=module;
    compat_wow_test_observed_thread=thread;compat_wow_test_observed_entry_error=GetLastError();++compat_wow_test_calls;
    SetLastError(0x447090u);
    return (HHOOK)(ULONG_PTR)0x1234u;
}
#define SetWindowsHookExA compat_wow_test_observed_native_registration
static HHOOK compat_wow_test_register_hook(int iHook,HOOKPROC proc,HINSTANCE module,DWORD ThreadId)
{
    struct { HOOKPROC Proc32; HINSTANCE hMod; } HkData={ proc,module };
    ULONG ul;
#include "native-hook.inc"
    return (HHOOK)ul;
}
#undef SetWindowsHookExA

static LRESULT CALLBACK compat_wow_test_callback(int code,WPARAM wp,LPARAM lp)
{(void)code;(void)wp;(void)lp;return 0;}
static DWORD WINAPI compat_wow_test_wait_thread(void *event)
{return WaitForSingleObject((HANDLE)event,10000)==WAIT_OBJECT_0?0:1;}
#define COMPAT_WOW_TEST_CHECK(value) do {if(!(value)){fprintf(stderr,"hook-boundary failed line=%u error=%lu\n",__LINE__,GetLastError());++compat_wow_test_errors;}}while(0)
static void compat_wow_test_check(HINSTANCE input,HOOKPROC proc,DWORD thread,HINSTANCE expected)
{
    unsigned before=compat_wow_test_calls;
    SetLastError(0x447123u);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_register_hook(WH_CBT,proc,input,thread)==(HHOOK)(ULONG_PTR)0x1234u);
    COMPAT_WOW_TEST_CHECK(GetLastError()==0x447090u && compat_wow_test_calls==before+1 &&
        compat_wow_test_observed_entry_error==0x447123u && compat_wow_test_observed_module==expected &&
        compat_wow_test_observed_thread==thread && compat_wow_test_observed_callback==proc && compat_wow_test_observed_kind==WH_CBT);
}
int main(int argc,char **argv)
{
    HINSTANCE self=GetModuleHandleA(NULL);
    HANDLE event,thread;
    DWORD tid,before=0,after=0,index;
    STARTUPINFOA startup={sizeof(startup)};
    PROCESS_INFORMATION child={0};
    char path[MAX_PATH],command[2*MAX_PATH];
    if(argc==2 && !strcmp(argv[1],"--child"))return 0;
    event=CreateEventW(NULL,TRUE,FALSE,NULL);
    COMPAT_WOW_TEST_CHECK(event!=NULL);if(!event)return 1;
    thread=CreateThread(NULL,0,compat_wow_test_wait_thread,event,0,&tid);
    COMPAT_WOW_TEST_CHECK(thread!=NULL);if(!thread){CloseHandle(event);return 1;}
    compat_wow_test_check(self,compat_wow_test_callback,GetCurrentThreadId(),self);
    COMPAT_WOW_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    for(index=0;index<16;index++)compat_wow_test_check(self,compat_wow_test_callback,tid,self);
    COMPAT_WOW_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
    compat_wow_test_check(self,compat_wow_test_callback,0,self);
    compat_wow_test_check(self,compat_wow_test_callback,MAXDWORD,self);
    compat_wow_test_check(NULL,compat_wow_test_callback,tid,NULL);
    compat_wow_test_check((HINSTANCE)(ULONG_PTR)1,compat_wow_test_callback,tid,(HINSTANCE)(ULONG_PTR)1);
    compat_wow_test_check(self,NULL,tid,self);
    SetEvent(event);COMPAT_WOW_TEST_CHECK(WaitForSingleObject(thread,10000)==WAIT_OBJECT_0);
    compat_wow_test_check(self,compat_wow_test_callback,tid,self); /* Still-held dead native thread. */
    COMPAT_WOW_TEST_CHECK(GetModuleFileNameA(NULL,path,sizeof(path))>0);
    sprintf_s(command,sizeof(command),"\"%s\" --child",path);
    COMPAT_WOW_TEST_CHECK(CreateProcessA(path,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
        NULL,NULL,&startup,&child));
    if(child.hProcess){
        compat_wow_test_check(self,compat_wow_test_callback,child.dwThreadId,self);
        COMPAT_WOW_TEST_CHECK(ResumeThread(child.hThread)!=(DWORD)-1);
        COMPAT_WOW_TEST_CHECK(WaitForSingleObject(child.hProcess,10000)==WAIT_OBJECT_0);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);
    }
    CloseHandle(thread);CloseHandle(event);
    printf("WOW_HOOK_NATIVE_BOUNDARY errors=%u calls=%u local=17 global=1 invalid=1 null=1 mismatch=1 callback=1 dead=1 foreign=1 handles=%lu/%lu\n",compat_wow_test_errors,compat_wow_test_calls,before,after);
    return compat_wow_test_errors?1:0;
}
