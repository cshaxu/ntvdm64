#include <windows.h>
#include <rpc.h>
#include <rpcasync.h>
#include <setjmp.h>
#include <stdio.h>

static RPC_ASYNC_STATE lib_win32_rpc_test_call;
static jmp_buf lib_win32_rpc_test_fatal;
static struct {
    DWORD init, wait, cancel, drain, complete;
    BOOL event_failed;
    const char *steps;
    unsigned failure;
} lib_win32_rpc_test_state;

#define LIB_WIN32_RPC_TEST_STEP(c, valid) do { if (*lib_win32_rpc_test_state.steps == (c) && (valid)) ++lib_win32_rpc_test_state.steps; else lib_win32_rpc_test_state.failure = __LINE__; } while (0)

static ULONGLONG lib_win32_rpc_test_now(void) { return 100; }
static DWORD lib_win32_rpc_test_init(RPC_ASYNC_STATE *call, DWORD size)
{
    LIB_WIN32_RPC_TEST_STEP('I', call == &lib_win32_rpc_test_call && size == sizeof(*call));
    return lib_win32_rpc_test_state.init;
}
static HANDLE lib_win32_rpc_test_event(LPSECURITY_ATTRIBUTES sa, BOOL manual, BOOL set, PCWSTR name)
{
    LIB_WIN32_RPC_TEST_STEP('E', !sa && manual && !set && !name);
    if (!lib_win32_rpc_test_state.event_failed) return (HANDLE)1;
    SetLastError(ERROR_NO_SYSTEM_RESOURCES);
    return NULL;
}
static DWORD lib_win32_rpc_test_one(HANDLE event, DWORD ms)
{
    if (ms == INFINITE) {
        LIB_WIN32_RPC_TEST_STEP('D', event == (HANDLE)1);
        return lib_win32_rpc_test_state.drain;
    }
    LIB_WIN32_RPC_TEST_STEP('W', event == (HANDLE)1 && ms == 17);
    if (lib_win32_rpc_test_state.wait == WAIT_FAILED) SetLastError(ERROR_INVALID_HANDLE);
    return lib_win32_rpc_test_state.wait;
}
static DWORD lib_win32_rpc_test_both(DWORD n, const HANDLE *handles, BOOL all, DWORD ms)
{
    LIB_WIN32_RPC_TEST_STEP('B', n == 2 && handles[0] == (HANDLE)2 && handles[1] == (HANDLE)1 && !all && ms == 17);
    return lib_win32_rpc_test_state.wait;
}
static DWORD lib_win32_rpc_test_cancel(RPC_ASYNC_STATE *call, BOOL abort)
{
    LIB_WIN32_RPC_TEST_STEP('C', call == &lib_win32_rpc_test_call && abort);
    return lib_win32_rpc_test_state.cancel;
}
static DWORD lib_win32_rpc_test_complete(RPC_ASYNC_STATE *call, DWORD *reply)
{
    LIB_WIN32_RPC_TEST_STEP('R', call == &lib_win32_rpc_test_call);
    if (reply) *reply = 42;
    return lib_win32_rpc_test_state.complete;
}
static BOOL lib_win32_rpc_test_close(HANDLE event)
{
    LIB_WIN32_RPC_TEST_STEP('X', event == (HANDLE)1);
    return TRUE;
}
static void lib_win32_rpc_test_fast(PEXCEPTION_RECORD record, PCONTEXT context, DWORD flags)
{
    LIB_WIN32_RPC_TEST_STEP('!', !record && !context && !flags);
    longjmp(lib_win32_rpc_test_fatal, 1);
}

#define GetTickCount64 lib_win32_rpc_test_now
#define RpcAsyncInitializeHandle lib_win32_rpc_test_init
#define CreateEventW lib_win32_rpc_test_event
#define WaitForMultipleObjects lib_win32_rpc_test_both
#define WaitForSingleObject lib_win32_rpc_test_one
#define RpcAsyncCancelCall lib_win32_rpc_test_cancel
#define RpcAsyncCompleteCall lib_win32_rpc_test_complete
#define CloseHandle lib_win32_rpc_test_close
#define RaiseFailFastException lib_win32_rpc_test_fast
#include "lib-win32/rpc/async_call_interface.h"

#define LIB_WIN32_RPC_TEST_CHECK(x) do { if (!(x) || lib_win32_rpc_test_state.failure || *lib_win32_rpc_test_state.steps) { fprintf(stderr, "async line %d mock %u pending %s\n", __LINE__, lib_win32_rpc_test_state.failure, lib_win32_rpc_test_state.steps); return 1; } } while (0)

int main(void)
{
    RPC_ASYNC_STATE *call = &lib_win32_rpc_test_call;
    lib_win32_rpc_test_state.steps = "";
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_remaining_ms(0) == INFINITE &&
        !lib_win32_rpc_remaining_ms(99) && !lib_win32_rpc_remaining_ms(100) &&
        lib_win32_rpc_remaining_ms(117) == 17 && lib_win32_rpc_remaining_ms(MAXULONGLONG) == INFINITE - 1);
    lib_win32_rpc_test_state.steps = "I";
    lib_win32_rpc_test_state.init = RPC_S_INVALID_ARG;
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_begin_async(call) == RPC_S_INVALID_ARG);
    lib_win32_rpc_test_state.steps = "IE";
    lib_win32_rpc_test_state.init = 0;
    lib_win32_rpc_test_state.event_failed = TRUE;
    LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_begin_async(call) == ERROR_NO_SYSTEM_RESOURCES);
    lib_win32_rpc_test_state.event_failed = FALSE;
    /* W=wait B=stop/event wait C=cancel D=drain R=complete X=close. */
    static const struct { DWORD error, wait, cancel, complete, result; const char *steps; } cases[] = {
        {0, WAIT_OBJECT_0, 0, 0, 42, "WRX"},
        {0, WAIT_OBJECT_0+1, 0, 0, 42, "BRX"},
        {0, WAIT_OBJECT_0, 0, RPC_S_CALL_FAILED, RPC_S_CALL_FAILED, "WRX"},
        {RPC_S_SERVER_UNAVAILABLE, 0, 0, 0, RPC_S_SERVER_UNAVAILABLE, "X"},
        {0, WAIT_OBJECT_0, 0, RPC_S_CALL_FAILED, ERROR_OPERATION_ABORTED, "BCDRX"},
        {0, WAIT_TIMEOUT, 0, 0, ERROR_TIMEOUT, "WCDRX"},
        {0, WAIT_FAILED, 0, 0, ERROR_INVALID_HANDLE, "WCDRX"},
        {0, WAIT_TIMEOUT, RPC_S_ACCESS_DENIED, RPC_S_CALL_FAILED, RPC_S_ACCESS_DENIED, "WCDRX"}
    };
    for (unsigned i = 0; i < ARRAYSIZE(cases); ++i) {
        lib_win32_rpc_test_state.steps = "IE";
        LIB_WIN32_RPC_TEST_CHECK(!lib_win32_rpc_begin_async(call) && call->NotificationType == RpcNotificationTypeEvent);
        lib_win32_rpc_test_state.steps = cases[i].steps;
        lib_win32_rpc_test_state.wait = cases[i].wait;
        lib_win32_rpc_test_state.cancel = cases[i].cancel;
        lib_win32_rpc_test_state.complete = cases[i].complete;
        HANDLE stop = cases[i].steps[0] == 'B' ? (HANDLE)2 : NULL;
        LIB_WIN32_RPC_TEST_CHECK(lib_win32_rpc_end_async(call, cases[i].error, stop, 17) == cases[i].result);
    }
    lib_win32_rpc_test_state.steps = "IE";
    LIB_WIN32_RPC_TEST_CHECK(!lib_win32_rpc_begin_async(call));
    lib_win32_rpc_test_state.steps = "WCD!";
    lib_win32_rpc_test_state.wait = WAIT_TIMEOUT;
    lib_win32_rpc_test_state.cancel = 0;
    lib_win32_rpc_test_state.drain = WAIT_FAILED;
    if (!setjmp(lib_win32_rpc_test_fatal)) {
        lib_win32_rpc_finish_async(call, 0, NULL, 17, NULL);
        return 2;
    }
    LIB_WIN32_RPC_TEST_CHECK(TRUE);
    return 0;
}
