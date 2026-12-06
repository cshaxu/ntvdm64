#include <windows.h>
#include <stdio.h>

/* Only fields reached by the source-projected function; not a product ABI. */
static struct { struct { HANDLE Handle; DWORD ID; } HeartBeat; } ThreadInfo;
static HANDLE begin_close, public_closed, finish_tail;
static LONG NTAPI NtAlertThread(HANDLE handle)
{
    if (!handle || !SetEvent(begin_close) ||
        WaitForSingleObject(public_closed, 5000) != WAIT_OBJECT_0)
        ExitProcess(20);
    return 0;
}
#include "heartbeat-stop.inc"

static DWORD WINAPI worker(LPVOID unused)
{
    (void)unused;
    if (WaitForSingleObject(begin_close, 5000) != WAIT_OBJECT_0) return 21;
    /* Mirror DelayHeartBeat's public-handle retirement before ExitThread.
     * The real unbinding tail is represented by an explicit native barrier. */
    CloseHandle(ThreadInfo.HeartBeat.Handle);
    ThreadInfo.HeartBeat.Handle = NULL;
    ThreadInfo.HeartBeat.ID = 0;
    SetEvent(public_closed);
    return WaitForSingleObject(finish_tail, 5000) == WAIT_OBJECT_0 ? 0 : 22;
}

int main(void)
{
    HANDLE retained;
    DWORD wait_error, result;
    begin_close = CreateEvent(NULL, TRUE, FALSE, NULL);
    public_closed = CreateEvent(NULL, TRUE, FALSE, NULL);
    finish_tail = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (!begin_close || !public_closed || !finish_tail) return 1;
    ThreadInfo.HeartBeat.Handle = CreateThread(NULL, 0, worker, NULL,
        CREATE_SUSPENDED, &ThreadInfo.HeartBeat.ID);
    if (!ThreadInfo.HeartBeat.Handle || !DuplicateHandle(GetCurrentProcess(),
        ThreadInfo.HeartBeat.Handle, GetCurrentProcess(), &retained, 0,
        FALSE, DUPLICATE_SAME_ACCESS)) return 2;
    if (ResumeThread(retained) == (DWORD)-1) return 3;
    SetLastError(ERROR_SUCCESS);
    TerminateHeartBeat();
    wait_error = GetLastError();
    if (wait_error != ERROR_INVALID_HANDLE ||
        WaitForSingleObject(retained, 0) != WAIT_TIMEOUT) return 4;
    /* A zero exit means the defect was reproduced, NOT a passing stop contract. */
    puts("HEARTBEAT_STOP_REPRODUCED returned_before_tail=1 wait_invalid_handle=1 production_contract_pass=0");
    if (!SetEvent(finish_tail) || WaitForSingleObject(retained, 5000) != WAIT_OBJECT_0 ||
        !GetExitCodeThread(retained, &result) || result) return 5;
    CloseHandle(retained);
    CloseHandle(finish_tail);
    CloseHandle(public_closed);
    CloseHandle(begin_close);
    return 0;
}
