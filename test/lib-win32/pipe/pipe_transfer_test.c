/* Deterministic fault-injection unit: exercise the production transfer body,
 * including simultaneous completion/death and pending-I/O drain ordering.
 * Actual pipe/kernel lifetime remains covered by the request/execution tests. */
#include <windows.h>
#include <stdio.h>
#include "lib-win32/pipe/pipe_transfer.h"
static DWORD last_error,remaining,step,wait_result,stop_result;
static BOOL pending,eof;
static DWORD fail_result;
static unsigned checks,failures,cancels,drains,calls;
#define CHECK(x) do { ++checks; if(!(x)) { ++failures; printf("FAIL line %d: %s\n",__LINE__,#x); } } while(0)
static DWORD WINAPI fake_error(void) { return last_error; }
static DWORD WINAPI fake_single(HANDLE handle,DWORD timeout)
{ CHECK(handle==(HANDLE)3 && !timeout);return stop_result; }
static BOOL WINAPI fake_reset(HANDLE event) { (void)event;return TRUE; }
static BOOL WINAPI fake_read(HANDLE pipe,LPVOID buffer,DWORD bytes,LPDWORD count,LPOVERLAPPED io)
{
    (void)pipe;(void)buffer;++calls;
    CHECK(io->hEvent==(HANDLE)1);
    CHECK(bytes==remaining);
    *count=eof ? 0 : (step>17 ? step : min(bytes,step));
    if(pending) { last_error=ERROR_IO_PENDING;return FALSE; }
    remaining-=*count;return TRUE;
}
static BOOL WINAPI fake_write(HANDLE pipe,LPCVOID buffer,DWORD bytes,LPDWORD count,LPOVERLAPPED io)
{ return fake_read(pipe,(LPVOID)buffer,bytes,count,io); }
static DWORD WINAPI fake_wait(DWORD count,const HANDLE *handles,BOOL all,DWORD timeout)
{
    CHECK(count==2 || count==3);CHECK(!all && timeout==INFINITE);
    CHECK(handles[0]==(HANDLE)1 && handles[1]==(HANDLE)2);
    if(wait_result==WAIT_FAILED)last_error=ERROR_INVALID_HANDLE;
    return wait_result;
}
static BOOL WINAPI fake_cancel(HANDLE pipe,LPOVERLAPPED io)
{ (void)pipe;(void)io;++cancels;return TRUE; }
static BOOL WINAPI fake_result(HANDLE pipe,LPOVERLAPPED io,LPDWORD count,BOOL wait)
{
    (void)pipe;(void)io;
    if(wait) { CHECK(cancels==1);++drains;last_error=ERROR_OPERATION_ABORTED;return FALSE; }
    if(fail_result) { last_error=fail_result;return FALSE; }
    *count=eof ? 0 : (remaining<step ? remaining : step);
    remaining-=*count;return TRUE;
}
#define GetLastError fake_error
#define WaitForSingleObject fake_single
#define ResetEvent fake_reset
#define ReadFile fake_read
#define WriteFile fake_write
#define WaitForMultipleObjects fake_wait
#define CancelIoEx fake_cancel
#define GetOverlappedResult fake_result
#include "lib-win32/pipe/pipe_transfer.c"
static void reset_case(void)
{
    last_error=0;remaining=17;step=3;wait_result=WAIT_OBJECT_0;
    stop_result=WAIT_TIMEOUT;pending=FALSE;eof=FALSE;fail_result=FALSE;
    cancels=drains=calls=0;
}
static DWORD interrupt(void *context,BOOL write)
{
    CHECK(context==&remaining && write && pending);
    return ERROR_PROCESS_ABORTED;
}
int main(void)
{
    BYTE bytes[17];DWORD error;
    reset_case();
    CHECK(!common_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,FALSE,bytes,17,NULL,NULL));
    CHECK(calls==6 && remaining==0);
    reset_case();pending=TRUE;
    /* Both I/O and peer death are signaled: Windows wait returns index zero.
     * Every partial completed chunk must win, not be discarded as peer loss. */
    CHECK(!common_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,TRUE,bytes,17,NULL,NULL));
    CHECK(calls==6 && remaining==0 && !cancels && !drains);
    reset_case();pending=TRUE;wait_result=WAIT_OBJECT_0+1;
    error=common_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,FALSE,bytes,17,NULL,NULL);
    CHECK(error==ERROR_BROKEN_PIPE && cancels==1 && drains==1);
    reset_case();pending=TRUE;wait_result=WAIT_OBJECT_0+2;
    error=common_pipe_transfer((HANDLE)4,(HANDLE)2,(HANDLE)3,(HANDLE)1,TRUE,bytes,17,NULL,NULL);
    CHECK(error==ERROR_OPERATION_ABORTED && cancels==1 && drains==1);
    reset_case();stop_result=WAIT_OBJECT_0;
    CHECK(common_pipe_transfer((HANDLE)4,(HANDLE)2,(HANDLE)3,(HANDLE)1,FALSE,bytes,17,NULL,NULL)==ERROR_OPERATION_ABORTED);
    CHECK(!calls && !cancels && !drains);
    reset_case();eof=TRUE;
    CHECK(common_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,FALSE,bytes,17,NULL,NULL)==ERROR_BROKEN_PIPE);
    reset_case();pending=TRUE;fail_result=ERROR_BROKEN_PIPE;
    CHECK(common_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,FALSE,bytes,17,NULL,NULL)==ERROR_BROKEN_PIPE);
    CHECK(!cancels && !drains);
    reset_case();pending=TRUE;fail_result=ERROR_IO_INCOMPLETE;
    CHECK(common_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,FALSE,bytes,17,NULL,NULL)==ERROR_IO_INCOMPLETE);
    CHECK(calls==1 && cancels==1 && drains==1);
    reset_case();
    CHECK(!common_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,FALSE,NULL,0,NULL,NULL));
    CHECK(!calls);
    reset_case();pending=TRUE;wait_result=WAIT_FAILED;
    CHECK(common_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,
        FALSE,bytes,17,NULL,NULL)==ERROR_INVALID_HANDLE);
    CHECK(calls==1 && cancels==1 && drains==1);
    reset_case();step=18;
    CHECK(common_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,
        FALSE,bytes,17,NULL,NULL)==ERROR_BROKEN_PIPE);
    CHECK(calls==1);
    reset_case();
    CHECK(common_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,
        FALSE,NULL,17,NULL,NULL)==ERROR_INVALID_PARAMETER);
    CHECK(!calls);
    reset_case();pending=TRUE;
    CHECK(common_pipe_transfer((HANDLE)4,(HANDLE)2,NULL,(HANDLE)1,TRUE,bytes,17,interrupt,&remaining)==ERROR_PROCESS_ABORTED);
    CHECK(calls==1 && cancels==1 && drains==1);
    printf("common/control transfer checks=%u failures=%u\n",checks,failures);
    return failures ? 1 : 0;
}
