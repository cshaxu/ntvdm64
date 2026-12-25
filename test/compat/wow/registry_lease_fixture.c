#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "registry_fixture_support.h"

static HANDLE compat_wow_test_entered, compat_wow_test_proceed, compat_wow_test_closing;
static HKEY compat_wow_test_slow_key, compat_wow_test_fault_key;
static volatile LONG compat_wow_test_closed_calls;
LONG WINAPI ntvdm_shadow_reg_enum_key(HKEY key, DWORD index, LPSTR name, DWORD size)
{
    (void)index; (void)name; (void)size;
    if (key==compat_wow_test_fault_key) RaiseException(0xe0123456,0,0,NULL);
    if (key==compat_wow_test_slow_key) {
        SetEvent(compat_wow_test_entered);
        if (WaitForSingleObject(compat_wow_test_proceed,5000)!=WAIT_OBJECT_0) ExitProcess(90);
    }
    return ERROR_SUCCESS;
}
LONG WINAPI ntvdm_shadow_reg_close_key(HKEY key)
{ (void)key; InterlockedIncrement(&compat_wow_test_closed_calls); return ERROR_SUCCESS; }
#ifndef WOW_REGISTRY_OWNER_SOURCE
#define WOW_REGISTRY_OWNER_SOURCE "compat/wow/wow_registry_binding.c"
#endif
#include WOW_REGISTRY_OWNER_SOURCE
static DWORD WINAPI compat_wow_test_query(void *key)
{ char name[8]; return wow_registry_enum_key((HKEY)key,0,name,sizeof(name)); }
static DWORD WINAPI compat_wow_test_close_token(void *key)
{ SetEvent(compat_wow_test_closing); return wow_registry_close_key((HKEY)key); }
static DWORD WINAPI compat_wow_test_shutdown_tokens(void *unused)
{ (void)unused; SetEvent(compat_wow_test_closing); compat_wow_registry_binding_shutdown(); return 0; }
static int compat_wow_test_join(HANDLE thread)
{
    DWORD code;
    COMPAT_WOW_TEST_CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    COMPAT_WOW_TEST_CHECK(GetExitCodeThread(thread,&code) && !code);
    CloseHandle(thread); return 0;
}
static int compat_wow_test_lifetime(BOOL baseline)
{
    HKEY a,b;
    HANDLE first, closer, other;
    DWORD progress;
    LONG before;
    compat_wow_test_entered=CreateEventW(NULL,TRUE,FALSE,NULL);
    compat_wow_test_proceed=CreateEventW(NULL,TRUE,FALSE,NULL);
    compat_wow_test_closing=CreateEventW(NULL,TRUE,FALSE,NULL);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_entered && compat_wow_test_proceed && compat_wow_test_closing);
    COMPAT_WOW_TEST_CHECK(!wow_registry_open_key(HKEY_CLASSES_ROOT,"a",&a));
    compat_wow_test_slow_key=(HKEY)(ULONG_PTR)(0x1000+compat_wow_test_opens);
    COMPAT_WOW_TEST_CHECK(!wow_registry_open_key(HKEY_CLASSES_ROOT,"b",&b));
    first=CreateThread(NULL,0,compat_wow_test_query,a,0,NULL); COMPAT_WOW_TEST_CHECK(first);
    COMPAT_WOW_TEST_CHECK(WaitForSingleObject(compat_wow_test_entered,5000)==WAIT_OBJECT_0);
    closer=CreateThread(NULL,0,compat_wow_test_close_token,a,0,NULL); COMPAT_WOW_TEST_CHECK(closer);
    COMPAT_WOW_TEST_CHECK(WaitForSingleObject(compat_wow_test_closing,5000)==WAIT_OBJECT_0);
    other=CreateThread(NULL,0,compat_wow_test_query,b,0,NULL); COMPAT_WOW_TEST_CHECK(other);
    progress=WaitForSingleObject(other,baseline ? 100 : 5000);
    COMPAT_WOW_TEST_CHECK(WaitForSingleObject(closer,0)==WAIT_TIMEOUT && compat_wow_test_closed_calls==0);
    if (!baseline) COMPAT_WOW_TEST_CHECK(progress==WAIT_OBJECT_0);
    SetEvent(compat_wow_test_proceed);
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_join(first) && !compat_wow_test_join(closer) && !compat_wow_test_join(other));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_closed_calls==1 && wow_registry_close_key(a)==ERROR_INVALID_HANDLE);
    printf("TOKEN_LIFETIME cross_key_progress=%u close_waits=1\n",progress==WAIT_OBJECT_0);
    ResetEvent(compat_wow_test_entered); ResetEvent(compat_wow_test_proceed); ResetEvent(compat_wow_test_closing);
    compat_wow_test_slow_key=(HKEY)(ULONG_PTR)(0x1000+compat_wow_test_opens);
    first=CreateThread(NULL,0,compat_wow_test_query,b,0,NULL); COMPAT_WOW_TEST_CHECK(first);
    COMPAT_WOW_TEST_CHECK(WaitForSingleObject(compat_wow_test_entered,5000)==WAIT_OBJECT_0);
    closer=CreateThread(NULL,0,compat_wow_test_shutdown_tokens,NULL,0,NULL); COMPAT_WOW_TEST_CHECK(closer);
    COMPAT_WOW_TEST_CHECK(WaitForSingleObject(compat_wow_test_closing,5000)==WAIT_OBJECT_0);
    COMPAT_WOW_TEST_CHECK(WaitForSingleObject(closer,20)==WAIT_TIMEOUT && compat_wow_test_closed_calls==1);
    SetEvent(compat_wow_test_proceed); COMPAT_WOW_TEST_CHECK(!compat_wow_test_join(first) && !compat_wow_test_join(closer));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_closed_calls==2 && wow_registry_close_key(b)==ERROR_INVALID_HANDLE);
    compat_wow_test_slow_key=NULL;
    if (!baseline) {
        BOOL caught=FALSE;
        unsigned saved=compat_wow_test_opens;
        before=compat_wow_test_closed_calls; compat_wow_test_opens=0x7fffefffu;
        COMPAT_WOW_TEST_CHECK(wow_registry_open_key(HKEY_CLASSES_ROOT,"reserved",&a)==ERROR_NOT_ENOUGH_MEMORY);
        COMPAT_WOW_TEST_CHECK(!a && compat_wow_test_closed_calls==before+1); compat_wow_test_opens=saved;
        COMPAT_WOW_TEST_CHECK(!wow_registry_open_key(HKEY_CLASSES_ROOT,"fault",&a));
        compat_wow_test_fault_key=(HKEY)(ULONG_PTR)(0x1000+compat_wow_test_opens);
        __try { (void)compat_wow_test_query(a); }
        __except(GetExceptionCode()==0xe0123456 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { caught=TRUE; }
        COMPAT_WOW_TEST_CHECK(caught); compat_wow_test_fault_key=NULL;
        closer=CreateThread(NULL,0,compat_wow_test_close_token,a,0,NULL); COMPAT_WOW_TEST_CHECK(closer && !compat_wow_test_join(closer));
        puts("TOKEN_EXCEPTION_PIN_RELEASED reserved_identity_rejected=1");
    }
    CloseHandle(compat_wow_test_entered); CloseHandle(compat_wow_test_proceed); CloseHandle(compat_wow_test_closing);
    return 0;
}
static int compat_wow_test_scale(ULONG count, BOOL measure)
{
    HKEY keys[4096];
    ULONG i, round;
    ULONG queries=measure ? 20000 : count;
    LARGE_INTEGER frequency,start,end;
    QueryPerformanceFrequency(&frequency);
    for(i=0;i<count;++i) COMPAT_WOW_TEST_CHECK(!wow_registry_open_key(HKEY_CLASSES_ROOT,"scale",&keys[i]));
    for(round=0;round<(measure ? 9u : 1u);++round) {
        QueryPerformanceCounter(&start);
        for(i=0;i<queries;++i) COMPAT_WOW_TEST_CHECK(!compat_wow_test_query(keys[(i*313u)%count]));
        QueryPerformanceCounter(&end);
        if(measure) printf("TOKEN count=%lu round=%lu queries=%lu us=%.3f\n",count,round,queries,
            1e6*(double)(end.QuadPart-start.QuadPart)/(double)frequency.QuadPart);
    }
    compat_wow_registry_binding_shutdown();
    for(i=0;i<count;++i) COMPAT_WOW_TEST_CHECK(wow_registry_close_key(keys[i])==ERROR_INVALID_HANDLE);
    return 0;
}
int __cdecl main(int argc, char **argv)
{
    BOOL baseline=argc==2 && !strcmp(argv[1],"--baseline");
    if(argc==2 && !strcmp(argv[1],"--unit")) {
        if(compat_wow_test_lifetime(FALSE) || compat_wow_test_scale(4096,FALSE)) return 1;
        puts("WOW_REGISTRY_LEASE_UNIT_PASS tokens=4096");
        return 0;
    }
    if(argc!=1 && !baseline) return 2;
    return compat_wow_test_lifetime(baseline) || compat_wow_test_scale(1,TRUE) || compat_wow_test_scale(16,TRUE) || compat_wow_test_scale(256,TRUE) || compat_wow_test_scale(4096,TRUE);
}
