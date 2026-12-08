#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "wow_registry_fixture_support.h"

static HANDLE entered, proceed, closing;
static HKEY slow_key, fault_key;
static volatile LONG closed_calls;
LONG WINAPI ntvdm_shadow_reg_enum_key(HKEY key, DWORD index, LPSTR name, DWORD size)
{
    (void)index; (void)name; (void)size;
    if (key==fault_key) RaiseException(0xe0123456,0,0,NULL);
    if (key==slow_key) {
        SetEvent(entered);
        if (WaitForSingleObject(proceed,5000)!=WAIT_OBJECT_0) ExitProcess(90);
    }
    return ERROR_SUCCESS;
}
LONG WINAPI ntvdm_shadow_reg_close_key(HKEY key)
{ (void)key; InterlockedIncrement(&closed_calls); return ERROR_SUCCESS; }
#ifndef WOW_REGISTRY_OWNER_SOURCE
#define WOW_REGISTRY_OWNER_SOURCE "compat/wow_registry_binding.c"
#endif
#include WOW_REGISTRY_OWNER_SOURCE
static DWORD WINAPI query(void *key)
{ char name[8]; return wow_registry_enum_key((HKEY)key,0,name,sizeof(name)); }
static DWORD WINAPI close_token(void *key)
{ SetEvent(closing); return wow_registry_close_key((HKEY)key); }
static DWORD WINAPI shutdown_tokens(void *unused)
{ (void)unused; SetEvent(closing); wow_registry_binding_shutdown(); return 0; }
static int join(HANDLE thread)
{
    DWORD code;
    CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(thread,&code) && !code);
    CloseHandle(thread); return 0;
}
static int lifetime(BOOL baseline)
{
    HKEY a,b;
    HANDLE first, closer, other;
    DWORD progress;
    LONG before;
    entered=CreateEventW(NULL,TRUE,FALSE,NULL);
    proceed=CreateEventW(NULL,TRUE,FALSE,NULL);
    closing=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(entered && proceed && closing);
    CHECK(!wow_registry_open_key(HKEY_CLASSES_ROOT,"a",&a));
    slow_key=(HKEY)(ULONG_PTR)(0x1000+opens);
    CHECK(!wow_registry_open_key(HKEY_CLASSES_ROOT,"b",&b));
    first=CreateThread(NULL,0,query,a,0,NULL); CHECK(first);
    CHECK(WaitForSingleObject(entered,5000)==WAIT_OBJECT_0);
    closer=CreateThread(NULL,0,close_token,a,0,NULL); CHECK(closer);
    CHECK(WaitForSingleObject(closing,5000)==WAIT_OBJECT_0);
    other=CreateThread(NULL,0,query,b,0,NULL); CHECK(other);
    progress=WaitForSingleObject(other,baseline ? 100 : 5000);
    CHECK(WaitForSingleObject(closer,0)==WAIT_TIMEOUT && closed_calls==0);
    if (!baseline) CHECK(progress==WAIT_OBJECT_0);
    SetEvent(proceed);
    CHECK(!join(first) && !join(closer) && !join(other));
    CHECK(closed_calls==1 && wow_registry_close_key(a)==ERROR_INVALID_HANDLE);
    printf("TOKEN_LIFETIME cross_key_progress=%u close_waits=1\n",progress==WAIT_OBJECT_0);
    ResetEvent(entered); ResetEvent(proceed); ResetEvent(closing);
    slow_key=(HKEY)(ULONG_PTR)(0x1000+opens);
    first=CreateThread(NULL,0,query,b,0,NULL); CHECK(first);
    CHECK(WaitForSingleObject(entered,5000)==WAIT_OBJECT_0);
    closer=CreateThread(NULL,0,shutdown_tokens,NULL,0,NULL); CHECK(closer);
    CHECK(WaitForSingleObject(closing,5000)==WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(closer,20)==WAIT_TIMEOUT && closed_calls==1);
    SetEvent(proceed); CHECK(!join(first) && !join(closer));
    CHECK(closed_calls==2 && wow_registry_close_key(b)==ERROR_INVALID_HANDLE);
    slow_key=NULL;
    if (!baseline) {
        BOOL caught=FALSE;
        DWORD saved=wow_registry_next_token;
        before=closed_calls; wow_registry_next_token=0x80000000u;
        CHECK(wow_registry_open_key(HKEY_CLASSES_ROOT,"reserved",&a)==ERROR_NOT_ENOUGH_MEMORY);
        CHECK(!a && closed_calls==before+1); wow_registry_next_token=saved;
        CHECK(!wow_registry_open_key(HKEY_CLASSES_ROOT,"fault",&a));
        fault_key=(HKEY)(ULONG_PTR)(0x1000+opens);
        __try { (void)query(a); }
        __except(GetExceptionCode()==0xe0123456 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { caught=TRUE; }
        CHECK(caught); fault_key=NULL;
        closer=CreateThread(NULL,0,close_token,a,0,NULL); CHECK(closer && !join(closer));
        puts("TOKEN_EXCEPTION_PIN_RELEASED reserved_identity_rejected=1");
    }
    CloseHandle(entered); CloseHandle(proceed); CloseHandle(closing);
    return 0;
}
static int scale(ULONG count, BOOL measure)
{
    HKEY keys[4096];
    ULONG i, round;
    ULONG queries=measure ? 20000 : count;
    LARGE_INTEGER frequency,start,end;
    QueryPerformanceFrequency(&frequency);
    for(i=0;i<count;++i) CHECK(!wow_registry_open_key(HKEY_CLASSES_ROOT,"scale",&keys[i]));
    for(round=0;round<(measure ? 9u : 1u);++round) {
        QueryPerformanceCounter(&start);
        for(i=0;i<queries;++i) CHECK(!query(keys[(i*313u)%count]));
        QueryPerformanceCounter(&end);
        if(measure) printf("TOKEN count=%lu round=%lu queries=%lu us=%.3f\n",count,round,queries,
            1e6*(double)(end.QuadPart-start.QuadPart)/(double)frequency.QuadPart);
    }
    wow_registry_binding_shutdown();
    for(i=0;i<count;++i) CHECK(wow_registry_close_key(keys[i])==ERROR_INVALID_HANDLE);
    return 0;
}
int __cdecl main(int argc, char **argv)
{
    BOOL baseline=argc==2 && !strcmp(argv[1],"--baseline");
    if(argc==2 && !strcmp(argv[1],"--unit")) {
        if(lifetime(FALSE) || scale(4096,FALSE)) return 1;
        puts("WOW_REGISTRY_LEASE_UNIT_PASS tokens=4096");
        return 0;
    }
    if(argc!=1 && !baseline) return 2;
    return lifetime(baseline) || scale(1,TRUE) || scale(16,TRUE) || scale(256,TRUE) || scale(4096,TRUE);
}
