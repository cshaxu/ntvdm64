#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/vm/mvdm_vm_ingress_interface.h"
#include "compat/vm/mvdm_vm_capture_interface.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/vm/mvdm_vm_command_entry_interface.h"
#include "compat/vm/mvdm_vm_continuation_store_interface.h"
#include <stdio.h>
#include <stdlib.h>

static unsigned compat_vm_test_checks, compat_vm_test_calls, compat_vm_test_stage, compat_vm_test_destroyed, compat_vm_test_texts, compat_vm_test_captured;
static int compat_vm_test_vm_mode;
static BOOL compat_vm_test_direct_dos;
static USHORT compat_vm_test_command_ds(void) { return 0x1234; }
static USHORT compat_vm_test_command_es(void) { return 0x3456; }
static ULONG compat_vm_test_command_esi(void) { return 0xabcd5678; }
BOOL compat_command_native_child_is_dos(uint16_t segment, uint16_t offset, uint16_t environment_segment)
{
    if (segment != 0x1234 || offset != 0x5678 || environment_segment != 0x3456) abort();
    return compat_vm_test_direct_dos;
}
static unsigned long compat_vm_test_far_target[2];
static uint16_t compat_vm_test_ip, compat_vm_test_return_ip;
static BOOL compat_vm_test_open = TRUE;
static compat_vm_rundown compat_vm_test_rundown;
compat_vm_rundown *compat_worker_exit_rundown = &compat_vm_test_rundown;
#define COMPAT_VM_TEST_CHECK(x) do { ++compat_vm_test_checks; if (!(x)) { fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x); exit(1); } } while (0)
void host_ica_lock(void) {}
void host_ica_unlock(void) {}
int c_getVM(void) { return compat_vm_test_vm_mode; }
void CALLF(unsigned long target[2])
{ ++compat_vm_test_calls; compat_vm_test_return_ip = compat_vm_test_ip; compat_vm_test_far_target[0] = target[0]; compat_vm_test_far_target[1] = target[1]; compat_vm_test_ip = (uint16_t)target[0]; }
static DWORD compat_vm_test_admission_thread;
static unsigned compat_vm_test_submissions;
DWORD compat_vm_notification_ready(void)
{ return compat_vm_test_open ? ERROR_SUCCESS : ERROR_NOT_READY; }
DWORD compat_vm_command_snapshot(uint32_t address, uint32_t bytes,
    compat_command_capture **capture, compat_vm_text **text)
{
    COMPAT_VM_TEST_CHECK(address == 100 && bytes == 20);
    if (compat_vm_test_stage == 1) return ERROR_INVALID_ADDRESS;
    if (compat_vm_test_stage == 2) return ERROR_INVALID_DATA;
    *capture = (compat_command_capture *)1; *text = (compat_vm_text *)1; return 0;
}
BOOL compat_command_capture_read(const compat_command_capture *capture, compat_command_capture_view *view)
{ (void)view; COMPAT_VM_TEST_CHECK(capture == (compat_command_capture *)1); return compat_vm_test_stage != 3; }
DWORD compat_vm_command_launch_prepare_guest(const compat_command_capture_view *view,
    const HANDLE defaults[3], compat_command_launch **launch)
{
    COMPAT_VM_TEST_CHECK(view && defaults);
    if (compat_vm_test_stage == 4) return ERROR_ACCESS_DENIED;
    *launch = (compat_command_launch *)1; return 0;
}
static DWORD compat_vm_test_submit(void *executor, uint32_t vm,
    compat_command_launch *launch, compat_vm_text *text, uint64_t *token)
{
    COMPAT_VM_TEST_CHECK(executor == (void *)1 && vm == 7);
    COMPAT_VM_TEST_CHECK(GetCurrentThreadId() == compat_vm_test_admission_thread);
    ++compat_vm_test_submissions;
    COMPAT_VM_TEST_CHECK(launch == (compat_command_launch *)1 && text == (compat_vm_text *)1);
    if (compat_vm_test_stage == 5) return ERROR_OPERATION_ABORTED;
    *token = UINT64_C(0x100000002); return 0;
}
void compat_command_launch_destroy(compat_command_launch *launch) { if (launch) ++compat_vm_test_destroyed; }
void compat_vm_text_destroy(compat_vm_text *text) { if (text) ++compat_vm_test_texts; }
void compat_command_capture_destroy(compat_command_capture *capture) { if (capture) ++compat_vm_test_captured; }
const compat_guest_memory_cpu_access *compat_guest_memory_cpu_access_current(void)
{
    static compat_guest_memory_cpu_access provider;
    provider.ica_lock = host_ica_lock;
    provider.ica_unlock = host_ica_unlock;
    provider.virtual_mode = c_getVM;
    provider.call_far = CALLF;
    provider.ds = compat_vm_test_command_ds;
    provider.es = compat_vm_test_command_es;
    provider.esi = compat_vm_test_command_esi;
    return &provider;
}

int main(void)
{
    uint64_t token;
    DWORD error;
    compat_vm_test_vm_mode = 1; compat_vm_test_ip = 0xffff;
    COMPAT_VM_TEST_CHECK(!compat_vm_command_enter(TRUE) && !compat_vm_test_calls && compat_vm_test_ip == 0xffff);
    COMPAT_VM_TEST_CHECK(compat_vm_ingress_register(0) == ERROR_NOT_READY);
    compat_vm_test_open = FALSE;
    COMPAT_VM_TEST_CHECK(compat_vm_ingress_register(0x12345678) == ERROR_NOT_READY);
    compat_vm_test_open = TRUE; compat_worker_exit_rundown = NULL;
    COMPAT_VM_TEST_CHECK(compat_vm_ingress_register(0x12345678) == ERROR_NOT_READY);
    compat_worker_exit_rundown = &compat_vm_test_rundown;
    COMPAT_VM_TEST_CHECK(!compat_vm_ingress_register(0x12345678));
    COMPAT_VM_TEST_CHECK(compat_vm_ingress_register(0x12345678) == ERROR_ALREADY_EXISTS);
    compat_vm_test_vm_mode = 0;
    COMPAT_VM_TEST_CHECK(!compat_vm_command_enter(TRUE) && !compat_vm_test_calls && compat_vm_test_ip == 0xffff);
    compat_vm_test_vm_mode = 1;
    compat_vm_test_direct_dos = TRUE;
    COMPAT_VM_TEST_CHECK(!compat_vm_command_enter(TRUE) && !compat_vm_test_calls && compat_vm_test_ip == 0xffff);
    compat_vm_test_direct_dos = FALSE;
    COMPAT_VM_TEST_CHECK(compat_vm_command_enter(TRUE) && compat_vm_test_calls == 1);
    COMPAT_VM_TEST_CHECK(compat_vm_test_return_ip == 0xffff && compat_vm_test_far_target[0] == 0x5678 && compat_vm_test_far_target[1] == 0x1234 && compat_vm_test_ip == 0x5678);
    compat_vm_test_direct_dos = TRUE; /* COMSPEC32 does not classify a DOS child. */
    compat_vm_test_ip = 17;
    COMPAT_VM_TEST_CHECK(compat_vm_command_enter(FALSE) && compat_vm_test_calls == 2 && compat_vm_test_return_ip == 17);
    compat_vm_ingress_reset();
    COMPAT_VM_TEST_CHECK(!compat_vm_command_enter(TRUE) && compat_vm_test_calls == 2 && compat_vm_test_ip == 0x5678);
    compat_vm_test_admission_thread = GetCurrentThreadId();
    compat_vm_command_bind(compat_vm_test_submit, (void *)1);
    for (compat_vm_test_stage = 0; compat_vm_test_stage < 6; ++compat_vm_test_stage) {
        compat_vm_test_destroyed = compat_vm_test_texts = compat_vm_test_captured = 0;
        token = UINT64_MAX;
        error = compat_vm_command_admit(7, 100, 20, &token);
        COMPAT_VM_TEST_CHECK(error == (DWORD)(compat_vm_test_stage == 1 ? ERROR_INVALID_ADDRESS : compat_vm_test_stage == 2 || compat_vm_test_stage == 3 ?
            ERROR_INVALID_DATA : compat_vm_test_stage == 4 ? ERROR_ACCESS_DENIED : compat_vm_test_stage == 5 ? ERROR_OPERATION_ABORTED : 0));
        COMPAT_VM_TEST_CHECK(token == (compat_vm_test_stage == 0 ? UINT64_C(0x100000002) : 0));
        COMPAT_VM_TEST_CHECK(compat_vm_test_captured == (compat_vm_test_stage == 0 || compat_vm_test_stage >= 3 ? 1u : 0u));
        COMPAT_VM_TEST_CHECK(compat_vm_test_texts == (compat_vm_test_stage >= 3 ? 1u : 0u));
        COMPAT_VM_TEST_CHECK(compat_vm_test_destroyed == (compat_vm_test_stage == 5 ? 1u : 0u));
    }
    COMPAT_VM_TEST_CHECK(compat_vm_test_submissions == 2);
    compat_vm_command_bind(NULL, NULL);
    compat_vm_test_stage = 0; token = UINT64_MAX;
    compat_vm_test_destroyed = compat_vm_test_texts = compat_vm_test_captured = 0;
    COMPAT_VM_TEST_CHECK(compat_vm_command_admit(7, 100, 20, &token) == ERROR_INVALID_PARAMETER);
    COMPAT_VM_TEST_CHECK(!token && compat_vm_test_submissions == 2 && compat_vm_test_destroyed == 1 && compat_vm_test_texts == 1 && compat_vm_test_captured == 1);
    printf("PASS %u ingress selection/ownership assertions; CCPU/broker boundaries mocked\n", compat_vm_test_checks);
    return 0;
}
