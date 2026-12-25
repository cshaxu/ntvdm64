/* Execute the actual launcher bootstrap with deterministic API boundaries.
 * No real process, clock delay, broker submission or guest is used here. */
#include <nt.h>
#include <stdio.h>
#include <stdlib.h>
static DWORD replies[4], calls, creates, waits, terminal;
static DWORD create_error, wait_error;
static DWORD image_error, image_checks;
static BOOL child_exited, process_closed, thread_closed;
static ULONGLONG clock_ms;
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)
static DWORD test_connect(DWORD remaining)
{
    CHECK(remaining && remaining <= 5000);
    DWORD index=calls++;
    return replies[index < 3 ? index : 3];
}
static ULONGLONG WINAPI test_clock(void) { return clock_ms; }
static BOOL WINAPI test_create(LPCWSTR app, LPWSTR command,
    LPSECURITY_ATTRIBUTES process_security, LPSECURITY_ATTRIBUTES thread_security,
    BOOL inherit, DWORD flags, LPVOID environment, LPCWSTR directory,
    LPSTARTUPINFOW startup, LPPROCESS_INFORMATION process)
{
    (void)app; (void)command; (void)process_security; (void)thread_security;
    (void)inherit; (void)flags; (void)environment; (void)directory; (void)startup;
    CHECK(command && !wcscmp(command,L"ntsrv.exe --id=0"));
    ++creates;
    if(create_error) { SetLastError(create_error); return FALSE; }
    process->hProcess=(HANDLE)1; process->hThread=(HANDLE)2;
    return TRUE;
}
static BOOL WINAPI test_close(HANDLE handle)
{
    if(handle==(HANDLE)2) {
        CHECK(!thread_closed && !process_closed);
        thread_closed=TRUE;
    } else {
        CHECK(handle==(HANDLE)1 && thread_closed && !process_closed);
        process_closed=TRUE;
    }
    return TRUE;
}
static DWORD WINAPI test_wait(HANDLE handle, DWORD interval)
{
    CHECK(handle==(HANDLE)1 && thread_closed && !process_closed && interval && interval<=50);
    ++waits; clock_ms += interval;
    if(wait_error) { SetLastError(wait_error); return WAIT_FAILED; }
    return child_exited ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
}
static BOOL WINAPI test_exit(HANDLE handle, LPDWORD code)
{ CHECK(handle==(HANDLE)1 && child_exited && !process_closed); *code=terminal; return TRUE; }

#define common_base_srv_connect_execution test_connect
#define common_base_srv_broker_package_check_image test_package_check_image
#define GetTickCount64 test_clock
#define CreateProcessW test_create
#define CloseHandle test_close
#define WaitForSingleObject test_wait
#define GetExitCodeProcess test_exit
#define compat_guest_fs_product_path_w test_product_path
#define wWinMain unused_launcher_entry
#include "../../src/run16-exe/main.c"
#undef GetTickCount64

DWORD compat_guest_fs_product_path_w(PCWSTR relative, PWSTR out, DWORD capacity)
{ (void)relative; CHECK(capacity >= 12); wcscpy_s(out,capacity,L"ntsrv.exe"); return 0; }
DWORD test_package_check_image(PCWSTR image)
{
    CHECK(!creates && !wcscmp(image,L"ntsrv.exe"));
    ++image_checks;
    return image_error;
}
static void reset(DWORD first, DWORD second, DWORD third, DWORD rest)
{
    replies[0]=first; replies[1]=second; replies[2]=third; replies[3]=rest;
    calls=creates=waits=terminal=create_error=wait_error=0;
    image_error=image_checks=0;
    child_exited=process_closed=thread_closed=FALSE;
    clock_ms=0;
}
int wmain(void)
{
    reset(RPC_S_SERVER_UNAVAILABLE,RPC_S_NO_INTERFACES,0,0);
    CHECK(connect_broker()==0);
    CHECK(calls==3 && creates==1 && process_closed && thread_closed && waits==2);
    CHECK(image_checks==1);
    reset(RPC_S_SERVER_UNAVAILABLE,0,0,0);
    image_error=ERROR_REVISION_MISMATCH;
    CHECK(connect_broker()==ERROR_REVISION_MISMATCH);
    CHECK(calls==1 && image_checks==1 && !creates && !waits);
    reset(RPC_S_NO_INTERFACES,0,0,0);
    CHECK(connect_broker()==RPC_S_NO_INTERFACES);
    CHECK(calls==1 && !creates && !process_closed && !thread_closed && !waits);
    reset(RPC_S_SERVER_UNAVAILABLE,ERROR_REVISION_MISMATCH,0,0);
    CHECK(connect_broker()==ERROR_REVISION_MISMATCH);
    CHECK(calls==2 && creates==1 && process_closed && thread_closed);
    reset(RPC_S_SERVER_UNAVAILABLE,RPC_S_CALL_FAILED,0,0);
    CHECK(connect_broker()==RPC_S_CALL_FAILED);
    CHECK(calls==2 && creates==1 && process_closed && thread_closed);
    reset(RPC_S_SERVER_UNAVAILABLE,RPC_S_NO_INTERFACES,0,0);
    child_exited=TRUE;
    terminal=ERROR_PROCESS_ABORTED;
    CHECK(connect_broker()==ERROR_PROCESS_ABORTED);
    CHECK(calls==1 && creates==1 && process_closed && thread_closed);
    reset(RPC_S_SERVER_UNAVAILABLE,0,0,0);
    child_exited=TRUE;
    CHECK(connect_broker()==ERROR_PROCESS_ABORTED);
    CHECK(calls==1 && creates==1 && process_closed && thread_closed);
    reset(ERROR_ACCESS_DENIED,0,0,0);
    child_exited=TRUE;
    terminal=RPC_S_DUPLICATE_ENDPOINT;
    CHECK(connect_broker()==ERROR_ACCESS_DENIED);
    CHECK(calls==1 && creates==1 && process_closed && thread_closed);
    reset(RPC_S_SERVER_UNAVAILABLE,0,0,0);
    create_error=ERROR_FILE_NOT_FOUND;
    CHECK(connect_broker()==ERROR_FILE_NOT_FOUND);
    CHECK(calls==1 && creates==1 && !process_closed && !thread_closed && !waits);
    reset(RPC_S_SERVER_UNAVAILABLE,0,0,0);
    wait_error=ERROR_INVALID_HANDLE;
    CHECK(connect_broker()==ERROR_INVALID_HANDLE);
    CHECK(calls==1 && creates==1 && process_closed && thread_closed && waits==1);
    reset(RPC_S_SERVER_UNAVAILABLE,RPC_S_NO_INTERFACES,
        RPC_S_NO_INTERFACES,RPC_S_NO_INTERFACES);
    CHECK(connect_broker()==ERROR_TIMEOUT);
    CHECK(clock_ms==5000 && creates==1 && process_closed && thread_closed && calls==100 && waits==100);
    reset(0,0,0,0);
    CHECK(connect_broker()==0 && calls==1 && !creates && !waits && !process_closed && !thread_closed);
    CHECK(!image_checks);
    printf("PASS %u launcher bootstrap assertions\n",checks);
    return 0;
}
