#include <windows.h>
#undef NDEBUG
#include <assert.h>

static BYTE compat_worker_test_handles[3];
static DWORD compat_worker_test_result;
static unsigned compat_worker_test_creates, compat_worker_test_signals, compat_worker_test_waits, compat_worker_test_closes;

static HANDLE compat_worker_test_create(void)
{
    return ++compat_worker_test_creates == 1 ? NULL : compat_worker_test_handles;
}

static DWORD compat_worker_test_many(DWORD count, const HANDLE *events, BOOL all, DWORD ms)
{
    assert(count == (ms ? 2u : 3u) && !all && (ms == 0 || ms == 17));
    for (DWORD i = 0; i < count; ++i) assert(events[i] == &compat_worker_test_handles[i]);
    SetLastError(ERROR_INVALID_HANDLE);
    return compat_worker_test_result;
}

#define CreateEventW(sa, manual, set, name) (assert(!(sa) && !(manual) && !(set) && !(name)), compat_worker_test_create())
#define SetEvent(h) (assert((h) == compat_worker_test_handles), ++compat_worker_test_signals)
#define WaitForSingleObject(h, ms) (assert((h) == compat_worker_test_handles && (ms) == INFINITE), ++compat_worker_test_waits)
#define CloseHandle(h) (assert((h) == compat_worker_test_handles), ++compat_worker_test_closes)
#define WaitForMultipleObjects compat_worker_test_many
#include "compat/worker/wait.c"
#include "compat/worker/worker_control.c"

static compat_vm_rundown compat_worker_test_group;
static unsigned compat_worker_test_step;

static DWORD compat_worker_test_close(void) { return ERROR_BUSY; }
static DWORD compat_worker_test_authorize(DWORD code)
{
    if (!code) assert(++compat_worker_test_step == 1);
    return code + 1;
}
static DWORD compat_worker_test_start(ULONG id, USHORT task, BOOL attach)
{
    assert(id == 0x10002 && task == 3 && attach);
    return ERROR_CANCELLED;
}

DWORD compat_vm_rundown_close(compat_vm_rundown *group)
{
    assert(group == &compat_worker_test_group && ++compat_worker_test_step == 2);
    return ERROR_SUCCESS;
}
void compat_vm_ingress_reset(void) { assert(++compat_worker_test_step == 3); }

int main(void)
{
    const compat_worker_hooks hooks = {compat_worker_test_close, compat_worker_test_authorize, compat_worker_test_start};
    assert(!compat_worker_ccpu_wait_begin());
    assert(compat_worker_ccpu_wait_begin() && compat_worker_ccpu_wait_begin());
    mvdm_softpc_ccpu_wait_signal();
    mvdm_softpc_ccpu_wait_for_event();
    compat_worker_ccpu_wait_end();
    compat_worker_ccpu_wait_end();
    mvdm_softpc_ccpu_wait_signal();
    mvdm_softpc_ccpu_wait_for_event();
    assert(compat_worker_test_creates == 2 && compat_worker_test_closes == 1);
    assert(compat_worker_test_signals == 1 && compat_worker_test_waits == 1);

    assert(!ntvdm_worker_lifecycle_input_terminal());
    compat_worker_input_terminal_events.server = &compat_worker_test_handles[0];
    compat_worker_input_terminal_events.worker_close = &compat_worker_test_handles[1];
    compat_worker_test_result = WAIT_TIMEOUT;
    assert(compat_worker_wait_terminal(17) == WAIT_TIMEOUT);
    compat_worker_input_terminal_events.console_close = &compat_worker_test_handles[2];
    SetLastError(ERROR_BUSY);
    assert(!ntvdm_worker_lifecycle_input_terminal());
    compat_worker_test_result = WAIT_FAILED;
    assert(!ntvdm_worker_lifecycle_input_terminal() && GetLastError() == ERROR_BUSY);
    compat_worker_test_result = WAIT_OBJECT_0 + 2;
    assert(ntvdm_worker_lifecycle_input_terminal() && GetLastError() == ERROR_BUSY);

    compat_worker_bind_control(&hooks);
    assert(mvdm_softpc_request_console_exit() == ERROR_BUSY && NtvdmAuthorizeExit(7) == 8);
    assert(NtvdmReportWowStartup(0x10002, 3, TRUE) == ERROR_CANCELLED);
    compat_worker_exit_rundown = &compat_worker_test_group;
    ntvdm_worker_lifecycle_authorize_exit();
    compat_worker_bind_control(NULL);
    ntvdm_worker_lifecycle_authorize_exit();
    assert(compat_worker_test_step == 3 && NtvdmAuthorizeExit(7) == 7);
    assert(mvdm_softpc_request_console_exit() == ERROR_INVALID_STATE);
    assert(NtvdmReportWowStartup(0, 0, FALSE) == ERROR_INVALID_STATE);
    return 0;
}
