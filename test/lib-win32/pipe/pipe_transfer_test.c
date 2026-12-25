/* Deterministic fault-injection unit: exercise the production transfer body,
 * including simultaneous completion/death and pending-I/O drain ordering.
 * Actual pipe/kernel lifetime remains covered by the request/execution tests. */
#include <windows.h>
#include <stdio.h>
#include "lib-win32/pipe/pipe_transfer_interface.h"
static DWORD lib_win32_pipe_test_last_error,lib_win32_pipe_test_remaining,lib_win32_pipe_test_step,lib_win32_pipe_test_wait_result,lib_win32_pipe_test_stop_result;
static BOOL lib_win32_pipe_test_pending,lib_win32_pipe_test_eof;
static DWORD lib_win32_pipe_test_fail_result;
static unsigned lib_win32_pipe_test_checks,lib_win32_pipe_test_failures,lib_win32_pipe_test_cancels,lib_win32_pipe_test_drains,lib_win32_pipe_test_calls;
#define LIB_WIN32_PIPE_TEST_CHECK(x) do { ++lib_win32_pipe_test_checks; if(!(x)) { ++lib_win32_pipe_test_failures; printf("FAIL line %d: %s\n",__LINE__,#x); } } while(0)
static DWORD WINAPI lib_win32_pipe_test_fake_error(void) { return lib_win32_pipe_test_last_error; }
static DWORD WINAPI lib_win32_pipe_test_fake_single(HANDLE handle,DWORD timeout)
{ LIB_WIN32_PIPE_TEST_CHECK(handle==(HANDLE)3 && !timeout);return lib_win32_pipe_test_stop_result; }
static BOOL WINAPI lib_win32_pipe_test_fake_reset(HANDLE event) { (void)event;return TRUE; }
static BOOL WINAPI lib_win32_pipe_test_fake_read(HANDLE pipe,LPVOID buffer,DWORD bytes,LPDWORD count,LPOVERLAPPED io)
{
    (void)pipe;(void)buffer;++lib_win32_pipe_test_calls;
    LIB_WIN32_PIPE_TEST_CHECK(io->hEvent==(HANDLE)1);
    LIB_WIN32_PIPE_TEST_CHECK(bytes==lib_win32_pipe_test_remaining);
    *count=lib_win32_pipe_test_eof ? 0 : (lib_win32_pipe_test_step>17 ? lib_win32_pipe_test_step : min(bytes,lib_win32_pipe_test_step));
    if(lib_win32_pipe_test_pending) { lib_win32_pipe_test_last_error=ERROR_IO_PENDING;return FALSE; }
    lib_win32_pipe_test_remaining-=*count;return TRUE;
}
static BOOL WINAPI lib_win32_pipe_test_fake_write(HANDLE pipe,LPCVOID buffer,DWORD bytes,LPDWORD count,LPOVERLAPPED io)
{ return lib_win32_pipe_test_fake_read(pipe,(LPVOID)buffer,bytes,count,io); }
static DWORD WINAPI lib_win32_pipe_test_fake_wait(DWORD count,const HANDLE *handles,BOOL all,DWORD timeout)
{
    LIB_WIN32_PIPE_TEST_CHECK(count==2 || count==3);LIB_WIN32_PIPE_TEST_CHECK(!all && timeout==INFINITE);
    LIB_WIN32_PIPE_TEST_CHECK(handles[0]==(HANDLE)1 && handles[1]==(HANDLE)2);
    if(lib_win32_pipe_test_wait_result==WAIT_FAILED)lib_win32_pipe_test_last_error=ERROR_INVALID_HANDLE;
    return lib_win32_pipe_test_wait_result;
}
static BOOL WINAPI lib_win32_pipe_test_fake_cancel(HANDLE pipe,LPOVERLAPPED io)
{ (void)pipe;(void)io;++lib_win32_pipe_test_cancels;return TRUE; }
static BOOL WINAPI lib_win32_pipe_test_fake_result(HANDLE pipe,LPOVERLAPPED io,LPDWORD count,BOOL wait)
{
    (void)pipe;(void)io;
    if(wait) { LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_test_cancels==1);++lib_win32_pipe_test_drains;lib_win32_pipe_test_last_error=ERROR_OPERATION_ABORTED;return FALSE; }
    if(lib_win32_pipe_test_fail_result) { lib_win32_pipe_test_last_error=lib_win32_pipe_test_fail_result;return FALSE; }
    *count=lib_win32_pipe_test_eof ? 0 : (lib_win32_pipe_test_remaining<lib_win32_pipe_test_step ? lib_win32_pipe_test_remaining : lib_win32_pipe_test_step);
    lib_win32_pipe_test_remaining-=*count;return TRUE;
}
#define GetLastError lib_win32_pipe_test_fake_error
#define WaitForSingleObject lib_win32_pipe_test_fake_single
#define ResetEvent lib_win32_pipe_test_fake_reset
#define ReadFile lib_win32_pipe_test_fake_read
#define WriteFile lib_win32_pipe_test_fake_write
#define WaitForMultipleObjects lib_win32_pipe_test_fake_wait
#define CancelIoEx lib_win32_pipe_test_fake_cancel
#define GetOverlappedResult lib_win32_pipe_test_fake_result
#include "lib-win32/pipe/pipe_transfer.c"
static void lib_win32_pipe_test_reset_case(void)
{
    lib_win32_pipe_test_last_error=0;lib_win32_pipe_test_remaining=17;lib_win32_pipe_test_step=3;lib_win32_pipe_test_wait_result=WAIT_OBJECT_0;
    lib_win32_pipe_test_stop_result=WAIT_TIMEOUT;lib_win32_pipe_test_pending=FALSE;lib_win32_pipe_test_eof=FALSE;lib_win32_pipe_test_fail_result=FALSE;
    lib_win32_pipe_test_cancels=lib_win32_pipe_test_drains=lib_win32_pipe_test_calls=0;
}
static DWORD lib_win32_pipe_test_interrupt(void *context,BOOL write)
{
    LIB_WIN32_PIPE_TEST_CHECK(context==&lib_win32_pipe_test_remaining && write && lib_win32_pipe_test_pending);
    return ERROR_PROCESS_ABORTED;
}
int main(void)
{
    BYTE bytes[17];DWORD error;
    lib_win32_pipe_test_reset_case();
    LIB_WIN32_PIPE_TEST_CHECK(!lib_win32_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,FALSE,bytes,17,NULL,NULL));
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_test_calls==6 && lib_win32_pipe_test_remaining==0);
    lib_win32_pipe_test_reset_case();lib_win32_pipe_test_pending=TRUE;
    /* Both I/O and peer death are signaled: Windows wait returns index zero.
     * Every partial completed chunk must win, not be discarded as peer loss. */
    LIB_WIN32_PIPE_TEST_CHECK(!lib_win32_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,TRUE,bytes,17,NULL,NULL));
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_test_calls==6 && lib_win32_pipe_test_remaining==0 && !lib_win32_pipe_test_cancels && !lib_win32_pipe_test_drains);
    lib_win32_pipe_test_reset_case();lib_win32_pipe_test_pending=TRUE;lib_win32_pipe_test_wait_result=WAIT_OBJECT_0+1;
    error=lib_win32_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,FALSE,bytes,17,NULL,NULL);
    LIB_WIN32_PIPE_TEST_CHECK(error==ERROR_BROKEN_PIPE && lib_win32_pipe_test_cancels==1 && lib_win32_pipe_test_drains==1);
    lib_win32_pipe_test_reset_case();lib_win32_pipe_test_pending=TRUE;lib_win32_pipe_test_wait_result=WAIT_OBJECT_0+2;
    error=lib_win32_pipe_transfer((HANDLE)4,(HANDLE)2,(HANDLE)3,(HANDLE)1,TRUE,bytes,17,NULL,NULL);
    LIB_WIN32_PIPE_TEST_CHECK(error==ERROR_OPERATION_ABORTED && lib_win32_pipe_test_cancels==1 && lib_win32_pipe_test_drains==1);
    lib_win32_pipe_test_reset_case();lib_win32_pipe_test_stop_result=WAIT_OBJECT_0;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer((HANDLE)4,(HANDLE)2,(HANDLE)3,(HANDLE)1,FALSE,bytes,17,NULL,NULL)==ERROR_OPERATION_ABORTED);
    LIB_WIN32_PIPE_TEST_CHECK(!lib_win32_pipe_test_calls && !lib_win32_pipe_test_cancels && !lib_win32_pipe_test_drains);
    lib_win32_pipe_test_reset_case();lib_win32_pipe_test_eof=TRUE;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,FALSE,bytes,17,NULL,NULL)==ERROR_BROKEN_PIPE);
    lib_win32_pipe_test_reset_case();lib_win32_pipe_test_pending=TRUE;lib_win32_pipe_test_fail_result=ERROR_BROKEN_PIPE;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,FALSE,bytes,17,NULL,NULL)==ERROR_BROKEN_PIPE);
    LIB_WIN32_PIPE_TEST_CHECK(!lib_win32_pipe_test_cancels && !lib_win32_pipe_test_drains);
    lib_win32_pipe_test_reset_case();lib_win32_pipe_test_pending=TRUE;lib_win32_pipe_test_fail_result=ERROR_IO_INCOMPLETE;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,FALSE,bytes,17,NULL,NULL)==ERROR_IO_INCOMPLETE);
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_test_calls==1 && lib_win32_pipe_test_cancels==1 && lib_win32_pipe_test_drains==1);
    lib_win32_pipe_test_reset_case();
    LIB_WIN32_PIPE_TEST_CHECK(!lib_win32_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,FALSE,NULL,0,NULL,NULL));
    LIB_WIN32_PIPE_TEST_CHECK(!lib_win32_pipe_test_calls);
    lib_win32_pipe_test_reset_case();lib_win32_pipe_test_pending=TRUE;lib_win32_pipe_test_wait_result=WAIT_FAILED;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,
        FALSE,bytes,17,NULL,NULL)==ERROR_INVALID_HANDLE);
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_test_calls==1 && lib_win32_pipe_test_cancels==1 && lib_win32_pipe_test_drains==1);
    lib_win32_pipe_test_reset_case();lib_win32_pipe_test_step=18;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,
        FALSE,bytes,17,NULL,NULL)==ERROR_BROKEN_PIPE);
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_test_calls==1);
    lib_win32_pipe_test_reset_case();
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,
        FALSE,NULL,17,NULL,NULL)==ERROR_INVALID_PARAMETER);
    LIB_WIN32_PIPE_TEST_CHECK(!lib_win32_pipe_test_calls);
    lib_win32_pipe_test_reset_case();lib_win32_pipe_test_pending=TRUE;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,TRUE,bytes,17,lib_win32_pipe_test_interrupt,&lib_win32_pipe_test_remaining)==ERROR_PROCESS_ABORTED);
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_test_calls==1 && lib_win32_pipe_test_cancels==1 && lib_win32_pipe_test_drains==1);
    printf("common/control transfer checks=%u failures=%u\n",lib_win32_pipe_test_checks,lib_win32_pipe_test_failures);
    return lib_win32_pipe_test_failures ? 1 : 0;
}
