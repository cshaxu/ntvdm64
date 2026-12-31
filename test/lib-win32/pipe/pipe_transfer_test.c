/* Deterministic fault-injection unit: exercise the production transfer body,
 * including simultaneous completion/death and pending-I/O drain ordering.
 * Actual pipe/kernel lifetime remains covered by the request/execution tests. */
#include <windows.h>
#include <stdio.h>
#include "lib-win32/pipe/pipe_transfer_interface.h"
static DWORD lib_win32_pipe_test_last_error,lib_win32_pipe_test_remaining,lib_win32_pipe_test_step,lib_win32_pipe_test_wait_result,lib_win32_pipe_test_stop_result;
static BOOL lib_win32_pipe_test_pending,lib_win32_pipe_test_eof;
static DWORD lib_win32_pipe_test_fail_result,lib_win32_pipe_test_reset_error,lib_win32_pipe_test_io_error;
static BYTE lib_win32_pipe_test_buffer[17];
static unsigned lib_win32_pipe_test_checks,lib_win32_pipe_test_failures,lib_win32_pipe_test_cancels,lib_win32_pipe_test_drains,lib_win32_pipe_test_calls;
#define LIB_WIN32_PIPE_TEST_CHECK(x) do { ++lib_win32_pipe_test_checks; if(!(x)) { ++lib_win32_pipe_test_failures; printf("FAIL line %d: %s\n",__LINE__,#x); } } while(0)
static DWORD WINAPI lib_win32_pipe_test_fake_error(void) { return lib_win32_pipe_test_last_error; }
static DWORD WINAPI lib_win32_pipe_test_fake_single(HANDLE handle,DWORD timeout)
{ LIB_WIN32_PIPE_TEST_CHECK(handle==(HANDLE)3 && !timeout);return lib_win32_pipe_test_stop_result; }
static BOOL WINAPI lib_win32_pipe_test_fake_reset(HANDLE event)
{
    LIB_WIN32_PIPE_TEST_CHECK(event==(HANDLE)1);
    lib_win32_pipe_test_last_error=lib_win32_pipe_test_reset_error;
    return !lib_win32_pipe_test_reset_error;
}
static BOOL WINAPI lib_win32_pipe_test_fake_read(HANDLE pipe,LPVOID buffer,DWORD bytes,LPDWORD count,LPOVERLAPPED io)
{
    ++lib_win32_pipe_test_calls;
    LIB_WIN32_PIPE_TEST_CHECK(pipe==(HANDLE)4 && bytes<=17 && buffer==lib_win32_pipe_test_buffer+(17-bytes));
    if(lib_win32_pipe_test_io_error){lib_win32_pipe_test_last_error=lib_win32_pipe_test_io_error;return FALSE;}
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
    lib_win32_pipe_test_reset_error=lib_win32_pipe_test_io_error=0;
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
    // One peer, one ordered stream. Only an outstanding request needs a drain.
    static const struct {
        BOOL write, pending;
        DWORD wake, completion, expected;
        unsigned calls, drain;
    } cases[] = {
        {FALSE,FALSE,0,0,0,6,0},
        {TRUE,TRUE,WAIT_OBJECT_0,0,0,6,0}, /* Completion wins over peer death. */
        {FALSE,TRUE,WAIT_OBJECT_0+1,0,ERROR_BROKEN_PIPE,1,1},
        {TRUE,TRUE,WAIT_OBJECT_0+2,0,ERROR_OPERATION_ABORTED,1,1},
        {FALSE,TRUE,WAIT_FAILED,0,ERROR_INVALID_HANDLE,1,1},
        {FALSE,TRUE,0,ERROR_BROKEN_PIPE,ERROR_BROKEN_PIPE,1,0},
        {FALSE,TRUE,0,ERROR_IO_INCOMPLETE,ERROR_IO_INCOMPLETE,1,1}
    };
    BYTE *bytes=lib_win32_pipe_test_buffer;
    HANDLE pipe=(HANDLE)4,peer=(HANDLE)2,event=(HANDLE)1;
    for(size_t i=0;i<ARRAYSIZE(cases);++i){
        lib_win32_pipe_test_reset_case();
        lib_win32_pipe_test_pending=cases[i].pending;
        lib_win32_pipe_test_wait_result=cases[i].wake;
        lib_win32_pipe_test_fail_result=cases[i].completion;
        HANDLE stop=cases[i].wake==WAIT_OBJECT_0+2 ? (HANDLE)3 : NULL;
        DWORD error=lib_win32_pipe_transfer(pipe,peer,stop,event,cases[i].write,bytes,17,NULL,NULL);
        LIB_WIN32_PIPE_TEST_CHECK(error==cases[i].expected && lib_win32_pipe_test_calls==cases[i].calls);
        LIB_WIN32_PIPE_TEST_CHECK(error || !lib_win32_pipe_test_remaining);
        LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_test_cancels==cases[i].drain && lib_win32_pipe_test_drains==cases[i].drain);
    }
    lib_win32_pipe_test_reset_case();
    LIB_WIN32_PIPE_TEST_CHECK(!lib_win32_pipe_transfer(pipe,peer,NULL,event,FALSE,NULL,0,NULL,NULL));
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer(pipe,peer,NULL,event,FALSE,NULL,17,NULL,NULL)==ERROR_INVALID_PARAMETER);
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer(pipe,NULL,NULL,event,FALSE,bytes,17,NULL,NULL)==ERROR_INVALID_PARAMETER);
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer(pipe,INVALID_HANDLE_VALUE,NULL,event,FALSE,bytes,17,NULL,NULL)==ERROR_INVALID_PARAMETER);
    lib_win32_pipe_test_stop_result=WAIT_OBJECT_0;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer(pipe,peer,(HANDLE)3,event,FALSE,bytes,17,NULL,NULL)==ERROR_OPERATION_ABORTED);
    lib_win32_pipe_test_reset_error=ERROR_INVALID_HANDLE;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer(pipe,peer,NULL,event,FALSE,bytes,17,NULL,NULL)==ERROR_INVALID_HANDLE);
    LIB_WIN32_PIPE_TEST_CHECK(!lib_win32_pipe_test_calls && !lib_win32_pipe_test_cancels && !lib_win32_pipe_test_drains);
    lib_win32_pipe_test_reset_case();
    lib_win32_pipe_test_io_error=ERROR_ACCESS_DENIED;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer(pipe,peer,NULL,event,FALSE,bytes,17,NULL,NULL)==ERROR_ACCESS_DENIED);
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_test_calls==1 && !lib_win32_pipe_test_cancels && !lib_win32_pipe_test_drains);
    lib_win32_pipe_test_reset_case();
    lib_win32_pipe_test_eof=TRUE;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer(pipe,peer,NULL,event,FALSE,bytes,17,NULL,NULL)==ERROR_BROKEN_PIPE);
    lib_win32_pipe_test_reset_case();
    lib_win32_pipe_test_step=18;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer(pipe,peer,NULL,event,FALSE,bytes,17,NULL,NULL)==ERROR_BROKEN_PIPE);
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_test_calls==1);
    lib_win32_pipe_test_reset_case();
    lib_win32_pipe_test_pending=TRUE;
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_transfer(pipe,peer,NULL,event,TRUE,bytes,17,lib_win32_pipe_test_interrupt,&lib_win32_pipe_test_remaining)==ERROR_PROCESS_ABORTED);
    LIB_WIN32_PIPE_TEST_CHECK(lib_win32_pipe_test_calls==1 && lib_win32_pipe_test_cancels==1 && lib_win32_pipe_test_drains==1);
    printf("pipe transfer checks=%u failures=%u\n",lib_win32_pipe_test_checks,lib_win32_pipe_test_failures);
    return lib_win32_pipe_test_failures ? 1 : 0;
}
