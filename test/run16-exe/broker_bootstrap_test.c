/* Execute the actual launcher bootstrap with deterministic API boundaries.
 * No real process, clock delay, broker submission or guest is used here. */
#include <nt.h>
#include <stdio.h>
#include <stdlib.h>
static DWORD run16_exe_test_replies[4], run16_exe_test_calls, run16_exe_test_creates, run16_exe_test_waits, run16_exe_test_terminal;
static DWORD run16_exe_test_create_error, run16_exe_test_wait_error;
static DWORD run16_exe_test_image_error, run16_exe_test_image_checks;
static BOOL run16_exe_test_child_exited, run16_exe_test_process_closed, run16_exe_test_thread_closed;
static ULONGLONG run16_exe_test_clock_ms;
static unsigned run16_exe_test_checks;
#define RUN16_EXE_TEST_CHECK(x) do { ++run16_exe_test_checks; if (!(x)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)
static DWORD run16_exe_test_connect(DWORD remaining)
{
    RUN16_EXE_TEST_CHECK(remaining && remaining <= 5000);
    DWORD index=run16_exe_test_calls++;
    return run16_exe_test_replies[index < 3 ? index : 3];
}
static ULONGLONG WINAPI run16_exe_test_clock(void) { return run16_exe_test_clock_ms; }
static BOOL WINAPI run16_exe_test_create(LPCWSTR app, LPWSTR command,
    LPSECURITY_ATTRIBUTES process_security, LPSECURITY_ATTRIBUTES thread_security,
    BOOL inherit, DWORD flags, LPVOID environment, LPCWSTR directory,
    LPSTARTUPINFOW startup, LPPROCESS_INFORMATION process)
{
    (void)app; (void)command; (void)process_security; (void)thread_security;
    (void)inherit; (void)flags; (void)environment; (void)directory; (void)startup;
    RUN16_EXE_TEST_CHECK(command && !wcscmp(command,L"ntsrv.exe --id=0"));
    ++run16_exe_test_creates;
    if(run16_exe_test_create_error) { SetLastError(run16_exe_test_create_error); return FALSE; }
    process->hProcess=(HANDLE)1; process->hThread=(HANDLE)2;
    return TRUE;
}
static BOOL WINAPI run16_exe_test_close(HANDLE handle)
{
    if(handle==(HANDLE)2) {
        RUN16_EXE_TEST_CHECK(!run16_exe_test_thread_closed && !run16_exe_test_process_closed);
        run16_exe_test_thread_closed=TRUE;
    } else {
        RUN16_EXE_TEST_CHECK(handle==(HANDLE)1 && run16_exe_test_thread_closed && !run16_exe_test_process_closed);
        run16_exe_test_process_closed=TRUE;
    }
    return TRUE;
}
static DWORD WINAPI run16_exe_test_wait(HANDLE handle, DWORD interval)
{
    RUN16_EXE_TEST_CHECK(handle==(HANDLE)1 && run16_exe_test_thread_closed && !run16_exe_test_process_closed && interval && interval<=50);
    ++run16_exe_test_waits; run16_exe_test_clock_ms += interval;
    if(run16_exe_test_wait_error) { SetLastError(run16_exe_test_wait_error); return WAIT_FAILED; }
    return run16_exe_test_child_exited ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
}
static BOOL WINAPI run16_exe_test_exit(HANDLE handle, LPDWORD code)
{ RUN16_EXE_TEST_CHECK(handle==(HANDLE)1 && run16_exe_test_child_exited && !run16_exe_test_process_closed); *code=run16_exe_test_terminal; return TRUE; }

#define common_base_srv_connect_execution run16_exe_test_connect
#define common_base_srv_broker_package_check_image run16_exe_test_package_check_image
#define GetTickCount64 run16_exe_test_clock
#define CreateProcessW run16_exe_test_create
#define CloseHandle run16_exe_test_close
#define WaitForSingleObject run16_exe_test_wait
#define GetExitCodeProcess run16_exe_test_exit
#define compat_guest_fs_product_path_w run16_exe_test_product_path
#define wWinMain run16_exe_test_unused_launcher_entry
#include "../../src/run16-exe/main.c"
#undef GetTickCount64

DWORD compat_guest_fs_product_path_w(PCWSTR relative, PWSTR out, DWORD capacity)
{ (void)relative; RUN16_EXE_TEST_CHECK(capacity >= 12); wcscpy_s(out,capacity,L"ntsrv.exe"); return 0; }
DWORD run16_exe_test_package_check_image(PCWSTR image)
{
    RUN16_EXE_TEST_CHECK(!run16_exe_test_creates && !wcscmp(image,L"ntsrv.exe"));
    ++run16_exe_test_image_checks;
    return run16_exe_test_image_error;
}
static void run16_exe_test_reset(DWORD first, DWORD second, DWORD third, DWORD rest)
{
    run16_exe_test_replies[0]=first; run16_exe_test_replies[1]=second; run16_exe_test_replies[2]=third; run16_exe_test_replies[3]=rest;
    run16_exe_test_calls=run16_exe_test_creates=run16_exe_test_waits=run16_exe_test_terminal=run16_exe_test_create_error=run16_exe_test_wait_error=0;
    run16_exe_test_image_error=run16_exe_test_image_checks=0;
    run16_exe_test_child_exited=run16_exe_test_process_closed=run16_exe_test_thread_closed=FALSE;
    run16_exe_test_clock_ms=0;
}
int wmain(void)
{
    run16_exe_test_reset(RPC_S_SERVER_UNAVAILABLE,RPC_S_NO_INTERFACES,0,0);
    RUN16_EXE_TEST_CHECK(run16_exe_connect_broker()==0);
    RUN16_EXE_TEST_CHECK(run16_exe_test_calls==3 && run16_exe_test_creates==1 && run16_exe_test_process_closed && run16_exe_test_thread_closed && run16_exe_test_waits==2);
    RUN16_EXE_TEST_CHECK(run16_exe_test_image_checks==1);
    run16_exe_test_reset(RPC_S_SERVER_UNAVAILABLE,0,0,0);
    run16_exe_test_image_error=ERROR_REVISION_MISMATCH;
    RUN16_EXE_TEST_CHECK(run16_exe_connect_broker()==ERROR_REVISION_MISMATCH);
    RUN16_EXE_TEST_CHECK(run16_exe_test_calls==1 && run16_exe_test_image_checks==1 && !run16_exe_test_creates && !run16_exe_test_waits);
    run16_exe_test_reset(RPC_S_NO_INTERFACES,0,0,0);
    RUN16_EXE_TEST_CHECK(run16_exe_connect_broker()==RPC_S_NO_INTERFACES);
    RUN16_EXE_TEST_CHECK(run16_exe_test_calls==1 && !run16_exe_test_creates && !run16_exe_test_process_closed && !run16_exe_test_thread_closed && !run16_exe_test_waits);
    run16_exe_test_reset(RPC_S_SERVER_UNAVAILABLE,ERROR_REVISION_MISMATCH,0,0);
    RUN16_EXE_TEST_CHECK(run16_exe_connect_broker()==ERROR_REVISION_MISMATCH);
    RUN16_EXE_TEST_CHECK(run16_exe_test_calls==2 && run16_exe_test_creates==1 && run16_exe_test_process_closed && run16_exe_test_thread_closed);
    run16_exe_test_reset(RPC_S_SERVER_UNAVAILABLE,RPC_S_CALL_FAILED,0,0);
    RUN16_EXE_TEST_CHECK(run16_exe_connect_broker()==RPC_S_CALL_FAILED);
    RUN16_EXE_TEST_CHECK(run16_exe_test_calls==2 && run16_exe_test_creates==1 && run16_exe_test_process_closed && run16_exe_test_thread_closed);
    run16_exe_test_reset(RPC_S_SERVER_UNAVAILABLE,RPC_S_NO_INTERFACES,0,0);
    run16_exe_test_child_exited=TRUE;
    run16_exe_test_terminal=ERROR_PROCESS_ABORTED;
    RUN16_EXE_TEST_CHECK(run16_exe_connect_broker()==ERROR_PROCESS_ABORTED);
    RUN16_EXE_TEST_CHECK(run16_exe_test_calls==1 && run16_exe_test_creates==1 && run16_exe_test_process_closed && run16_exe_test_thread_closed);
    run16_exe_test_reset(RPC_S_SERVER_UNAVAILABLE,0,0,0);
    run16_exe_test_child_exited=TRUE;
    RUN16_EXE_TEST_CHECK(run16_exe_connect_broker()==ERROR_PROCESS_ABORTED);
    RUN16_EXE_TEST_CHECK(run16_exe_test_calls==1 && run16_exe_test_creates==1 && run16_exe_test_process_closed && run16_exe_test_thread_closed);
    run16_exe_test_reset(ERROR_ACCESS_DENIED,0,0,0);
    run16_exe_test_child_exited=TRUE;
    run16_exe_test_terminal=RPC_S_DUPLICATE_ENDPOINT;
    RUN16_EXE_TEST_CHECK(run16_exe_connect_broker()==ERROR_ACCESS_DENIED);
    RUN16_EXE_TEST_CHECK(run16_exe_test_calls==1 && run16_exe_test_creates==1 && run16_exe_test_process_closed && run16_exe_test_thread_closed);
    run16_exe_test_reset(RPC_S_SERVER_UNAVAILABLE,0,0,0);
    run16_exe_test_create_error=ERROR_FILE_NOT_FOUND;
    RUN16_EXE_TEST_CHECK(run16_exe_connect_broker()==ERROR_FILE_NOT_FOUND);
    RUN16_EXE_TEST_CHECK(run16_exe_test_calls==1 && run16_exe_test_creates==1 && !run16_exe_test_process_closed && !run16_exe_test_thread_closed && !run16_exe_test_waits);
    run16_exe_test_reset(RPC_S_SERVER_UNAVAILABLE,0,0,0);
    run16_exe_test_wait_error=ERROR_INVALID_HANDLE;
    RUN16_EXE_TEST_CHECK(run16_exe_connect_broker()==ERROR_INVALID_HANDLE);
    RUN16_EXE_TEST_CHECK(run16_exe_test_calls==1 && run16_exe_test_creates==1 && run16_exe_test_process_closed && run16_exe_test_thread_closed && run16_exe_test_waits==1);
    run16_exe_test_reset(RPC_S_SERVER_UNAVAILABLE,RPC_S_NO_INTERFACES,
        RPC_S_NO_INTERFACES,RPC_S_NO_INTERFACES);
    RUN16_EXE_TEST_CHECK(run16_exe_connect_broker()==ERROR_TIMEOUT);
    RUN16_EXE_TEST_CHECK(run16_exe_test_clock_ms==5000 && run16_exe_test_creates==1 && run16_exe_test_process_closed && run16_exe_test_thread_closed && run16_exe_test_calls==100 && run16_exe_test_waits==100);
    run16_exe_test_reset(0,0,0,0);
    RUN16_EXE_TEST_CHECK(run16_exe_connect_broker()==0 && run16_exe_test_calls==1 && !run16_exe_test_creates && !run16_exe_test_waits && !run16_exe_test_process_closed && !run16_exe_test_thread_closed);
    RUN16_EXE_TEST_CHECK(!run16_exe_test_image_checks);
    printf("PASS %u launcher bootstrap assertions\n",run16_exe_test_checks);
    return 0;
}
