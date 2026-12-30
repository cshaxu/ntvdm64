#include "worker_lifecycle.h"
#include <setjmp.h>
#include <stdio.h>

/* Run the production close callback when the owner joins its worker. */
static ntvdm_exe_session ntvdm_exe_test_owner;
static jmp_buf ntvdm_exe_test_blocked;
static unsigned ntvdm_exe_test_checks,ntvdm_exe_test_failures;
#define NTVDM_EXE_TEST_CHECK(x) do {++ntvdm_exe_test_checks;if(!(x)){++ntvdm_exe_test_failures;printf("FAIL %u %s\n",__LINE__,#x);}} while(0)
static struct {
    LPTHREAD_START_ROUTINE entry;
    void *argument;
    LONG caller;
    unsigned mode,joins,closes,exits,handlers,unbinds;
    UINT result;
} ntvdm_exe_test_close;

static HANDLE ntvdm_exe_test_spawn(LPSECURITY_ATTRIBUTES,SIZE_T,LPTHREAD_START_ROUTINE,void *,DWORD,DWORD *);
static DWORD ntvdm_exe_test_join(HANDLE,DWORD);
static BOOL ntvdm_exe_test_close_thread(HANDLE);
static BOOL ntvdm_exe_test_terminate(HANDLE,UINT);
#define GetCurrentThreadId() ntvdm_exe_test_close.caller
#define GetCurrentProcess() (&ntvdm_exe_test_owner)
#define CreateThread ntvdm_exe_test_spawn
#define WaitForSingleObject ntvdm_exe_test_join
#define CloseHandle ntvdm_exe_test_close_thread
#define TerminateProcess ntvdm_exe_test_terminate
#include "worker-close.inc"
#undef GetCurrentThreadId
#undef GetCurrentProcess
#undef CreateThread
#undef WaitForSingleObject
#undef TerminateProcess
#undef CloseHandle

UINT VdmExitCode;
int ntvdm_exe_session_thread_bind(ntvdm_exe_session *owner){return owner==&ntvdm_exe_test_owner;}
int session_thread_unbind(ntvdm_exe_session *owner)
{
    ++ntvdm_exe_test_close.unbinds;
    return owner==&ntvdm_exe_test_owner;
}
BOOL CntrlHandler(ULONG type)
{
    NTVDM_EXE_TEST_CHECK(type==CTRL_CLOSE_EVENT && ntvdm_exe_lifecycle.exit_owner==2);
    ++ntvdm_exe_test_close.handlers;
    if(ntvdm_exe_test_close.mode==2)longjmp(ntvdm_exe_test_blocked,1);
    return TRUE;
}
VOID TerminateVDM(void)
{
    NTVDM_EXE_TEST_CHECK(VdmExitCode==(ntvdm_exe_test_close.mode==4 ? ERROR_INVALID_HANDLE : 0u));
    ++ntvdm_exe_test_close.handlers;
}
static HANDLE ntvdm_exe_test_spawn(LPSECURITY_ATTRIBUTES attrs,SIZE_T stack,LPTHREAD_START_ROUTINE entry,
                                  void *owner,DWORD flags,DWORD *id)
{
    NTVDM_EXE_TEST_CHECK(!attrs && !stack && entry && !flags && !id && !ntvdm_exe_test_close.entry);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_lifecycle.exit_owner==1);
    ntvdm_exe_test_close.entry=entry;
    ntvdm_exe_test_close.argument=owner;
    return ntvdm_exe_test_close.mode==5 ? NULL : &ntvdm_exe_test_close;
}
static DWORD ntvdm_exe_test_join(HANDLE thread,DWORD timeout)
{
    NTVDM_EXE_TEST_CHECK(thread==&ntvdm_exe_test_close && !ntvdm_exe_test_close.joins);
    NTVDM_EXE_TEST_CHECK(timeout==5000u && timeout==COMMON_PROTOCOL_LIFECYCLE_GRACE_MS);
    ++ntvdm_exe_test_close.joins;
    ntvdm_exe_test_close.caller=2;
    if(setjmp(ntvdm_exe_test_blocked)){
        ntvdm_exe_test_close.caller=1;
        return WAIT_TIMEOUT;
    }
    DWORD result=ntvdm_exe_test_close.entry(ntvdm_exe_test_close.argument);
    ntvdm_exe_test_close.caller=1;
    NTVDM_EXE_TEST_CHECK(result==(ntvdm_exe_test_close.mode==1 ? ERROR_INVALID_STATE : 0u));
    return WAIT_OBJECT_0;
}
static BOOL ntvdm_exe_test_close_thread(HANDLE thread)
{
    NTVDM_EXE_TEST_CHECK(thread==&ntvdm_exe_test_close && ntvdm_exe_lifecycle.exit_owner==2);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_close.joins==1 && !ntvdm_exe_test_close.closes);
    ++ntvdm_exe_test_close.closes;
    return TRUE;
}
static BOOL ntvdm_exe_test_terminate(HANDLE process,UINT code)
{
    unsigned joined=ntvdm_exe_test_close.mode<=2 ? 1u : 0u;
    NTVDM_EXE_TEST_CHECK(process==&ntvdm_exe_test_owner && ntvdm_exe_test_close.caller==1);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_close.joins==joined && ntvdm_exe_test_close.closes==joined);
    ++ntvdm_exe_test_close.exits;
    ntvdm_exe_test_close.result=code;
    return TRUE;
}
static void ntvdm_exe_test_run_case(unsigned mode,UINT expected,unsigned handlers,unsigned unbinds)
{
    ZeroMemory(&ntvdm_exe_test_close,sizeof(ntvdm_exe_test_close));
    ntvdm_exe_test_close.mode=mode;
    ntvdm_exe_test_close.caller=1;
    ntvdm_exe_lifecycle.exit_owner=0;
    VdmExitCode=0;
    if(mode==4)ntvdm_exe_service_lost(&ntvdm_exe_test_owner);
    else if(mode==3)ntvdm_exe_worker_instruction(&ntvdm_exe_test_owner);
    else ntvdm_exe_console_instruction(mode==1 ? NULL : &ntvdm_exe_test_owner);
    NTVDM_EXE_TEST_CHECK((ntvdm_exe_test_close.entry!=NULL)==(mode<=2 || mode==5));
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_close.exits==1 && ntvdm_exe_test_close.result==expected);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_close.handlers==handlers && ntvdm_exe_test_close.unbinds==unbinds);
}
int main(void)
{
    ntvdm_exe_test_run_case(0,(UINT)CONTROL_C_EXIT,1,1);
    ntvdm_exe_test_run_case(1,(UINT)CONTROL_C_EXIT,0,0);
    ntvdm_exe_test_run_case(2,(UINT)CONTROL_C_EXIT,1,0);
    ntvdm_exe_test_run_case(3,ERROR_CANCELLED,1,1);
    ntvdm_exe_test_run_case(4,ERROR_INVALID_HANDLE,1,1);
    ntvdm_exe_test_run_case(5,(UINT)CONTROL_C_EXIT,0,0);
    printf("%s worker shutdown: %u assertions, %u failures\n",ntvdm_exe_test_failures ? "FAIL" : "PASS",ntvdm_exe_test_checks,ntvdm_exe_test_failures);
    return ntvdm_exe_test_failures ? 1 : 0;
}
