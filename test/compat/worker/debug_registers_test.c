/* Exercise Compat with a bounded CPU provider double. */
#include <stdio.h>
#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/guest-memory/mvdm_softpc_effective_address_interface.h"

void mvdm_keyboard_reset_pending_irq(int pending);
void retrieve_descr_fields(BYTE *rights, ULONG *base, ULONG *limit, ULONG address);
static BOOL compat_worker_test_fail_debug_allocation;
static LPVOID WINAPI compat_worker_test_debug_heap_alloc(HANDLE heap, DWORD flags, SIZE_T bytes);
#define HeapAlloc compat_worker_test_debug_heap_alloc
#include "../../../src/compat/worker/dbg_registers.c"
#undef HeapAlloc

static LPVOID WINAPI compat_worker_test_debug_heap_alloc(HANDLE heap, DWORD flags, SIZE_T bytes)
{
    if (compat_worker_test_fail_debug_allocation) return NULL;
    return HeapAlloc(heap, flags, bytes);
}

static struct { ULONG base, limit; USHORT AR; } compat_worker_test_supplied;
static int compat_worker_test_outside, compat_worker_test_applies;
static ULONG compat_worker_test_registers_in_use[6];
static BOOL compat_worker_test_debug_exception_pending;
static void compat_worker_test_apply_debug(const ULONG *registers)
{
    ++compat_worker_test_applies;
    memcpy(compat_worker_test_registers_in_use, registers, sizeof(compat_worker_test_registers_in_use));
}
static void compat_worker_test_restore_debug(const ULONG *registers, BOOL pending)
{
    memcpy(compat_worker_test_registers_in_use, registers, sizeof(compat_worker_test_registers_in_use));
    compat_worker_test_debug_exception_pending = pending;
}
static void compat_worker_test_capture_debug(ULONG *registers, BOOL *pending)
{
    memcpy(registers, compat_worker_test_registers_in_use, sizeof(compat_worker_test_registers_in_use));
    *pending = compat_worker_test_debug_exception_pending;
}
static BOOL compat_worker_test_selector_outside_gdt_ldt(USHORT selector, ULONG *address)
{
    (void)selector;
    *address = 0x100;
    return compat_worker_test_outside;
}
static void compat_worker_test_descriptor_fields(ULONG address, ULONG *base, ULONG *limit, USHORT *access)
{
    (void)address;
    *base = compat_worker_test_supplied.base;
    *limit = compat_worker_test_supplied.limit;
    *access = compat_worker_test_supplied.AR;
}
static USHORT compat_worker_test_supplied_msw;
static ULONG compat_worker_test_supplied_flags;
static int compat_worker_test_irq_sequence;
static USHORT compat_worker_test_c_get_msw(void) { return compat_worker_test_supplied_msw; }
static ULONG compat_worker_test_c_get_eflags(void) { return compat_worker_test_supplied_flags; }
static BOOL compat_worker_test_host_delay_hw_interrupt(int irq, int count, ULONG delay)
{
    compat_worker_test_irq_sequence = (irq == 1 && count == 0 && delay == 0xffffffff &&
        compat_worker_test_irq_sequence == 0) ? 1 : -1;
    return TRUE;
}
static void compat_worker_test_ica_hw_interrupt_cancel(ULONG adapter, ULONG line)
{
    compat_worker_test_irq_sequence = (adapter == 0 && line == 1 && compat_worker_test_irq_sequence == 1) ? 2 : -1;
}

static const compat_guest_memory_cpu_access *compat_worker_test_cpu(void)
{
    static const compat_guest_memory_cpu_access cpu = {
        .capture_debug = compat_worker_test_capture_debug,
        .restore_debug = compat_worker_test_restore_debug,
        .apply_debug = compat_worker_test_apply_debug,
        .selector_outside = compat_worker_test_selector_outside_gdt_ldt,
        .descriptor_fields = compat_worker_test_descriptor_fields,
        .machine_status = compat_worker_test_c_get_msw,
        .flags = compat_worker_test_c_get_eflags,
        .delay_interrupt = compat_worker_test_host_delay_hw_interrupt,
        .cancel_interrupt = compat_worker_test_ica_hw_interrupt_cancel
    };
    return &cpu;
}

#define COMPAT_WORKER_TEST_CHECK(x) do { if (!(x)) { printf("FAIL line=%d\n", __LINE__); return 1; } } while (0)
int main(void)
{
    COMPAT_WORKER_TEST_CHECK(compat_guest_memory_cpu_access_install(compat_worker_test_cpu()));
    ULONG output[6], input[6] = {10,11,12,13,16,17};
    mvdm_keyboard_reset_pending_irq(0);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_irq_sequence == 0);
    mvdm_keyboard_reset_pending_irq(1);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_irq_sequence == 2);
    {
        ULONG base, limit, access, address;
        BYTE rights[3] = {0x12, 0, 0x34};
        compat_worker_test_supplied.base = 0x12345000; compat_worker_test_supplied.limit = 0x23456; compat_worker_test_supplied.AR = 0x1f2;
        retrieve_descr_fields(&rights[1], &base, &limit, 0x80);
        COMPAT_WORKER_TEST_CHECK(base == compat_worker_test_supplied.base && rights[1] == 0xf2 && limit == compat_worker_test_supplied.limit);
        COMPAT_WORKER_TEST_CHECK(rights[0] == 0x12 && rights[2] == 0x34);
        compat_worker_test_supplied.limit = 0xaabcdfff;
        retrieve_descr_fields(&rights[1], &base, &limit, 0x80);
        COMPAT_WORKER_TEST_CHECK(limit == compat_worker_test_supplied.limit && base == compat_worker_test_supplied.base);
        compat_worker_test_supplied.limit = 0x23456;
        COMPAT_WORKER_TEST_CHECK(compat_guest_memory_softpc_protected_segment(8, &base, &limit, &access));
        COMPAT_WORKER_TEST_CHECK(base == compat_worker_test_supplied.base && limit == compat_worker_test_supplied.limit && access == compat_worker_test_supplied.AR);
        COMPAT_WORKER_TEST_CHECK(!compat_guest_memory_softpc_protected_segment(8, NULL, &limit, &access));
        compat_worker_test_supplied_msw = 0; compat_worker_test_supplied_flags = 0;
        COMPAT_WORKER_TEST_CHECK(mvdm_softpc_effective_address(0x1234, 0x20, &address) && address == 0x12360);
        compat_worker_test_supplied_msw = 1; compat_worker_test_supplied_flags = 0x20000;
        COMPAT_WORKER_TEST_CHECK(mvdm_softpc_effective_address(0x1234, 0x20, &address) && address == 0x12360);
        compat_worker_test_supplied_flags = 0;
        COMPAT_WORKER_TEST_CHECK(mvdm_softpc_effective_address(8, 0x20, &address) && address == compat_worker_test_supplied.base + 0x20);
        compat_worker_test_outside = 1;
        COMPAT_WORKER_TEST_CHECK(!mvdm_softpc_effective_address(8, 0x20, &address));
        COMPAT_WORKER_TEST_CHECK(!effective_addr(8, 0x20));
        compat_worker_test_outside = 0;
        compat_worker_test_supplied_msw = 0;
    }
    COMPAT_WORKER_TEST_CHECK(DpmiSetDebugRegisters(input) && compat_worker_test_applies == 1);
    COMPAT_WORKER_TEST_CHECK(memcmp(compat_worker_test_registers_in_use, input, sizeof(compat_worker_test_registers_in_use)) == 0);
    COMPAT_WORKER_TEST_CHECK(DpmiGetDebugRegisters(output) && !memcmp(output, input, sizeof output));
    COMPAT_WORKER_TEST_CHECK(!mvdm_debug_task_register(0));
    compat_worker_test_fail_debug_allocation = TRUE;
    COMPAT_WORKER_TEST_CHECK(!mvdm_debug_task_register(100) && GetLastError() == ERROR_NOT_ENOUGH_MEMORY);
    COMPAT_WORKER_TEST_CHECK(!mvdm_debug_task_exchange(0, 100) && GetLastError() == ERROR_INVALID_STATE);
    compat_worker_test_fail_debug_allocation = FALSE;
    compat_worker_test_registers_in_use[0] = 88;
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_register(100));
    mvdm_debug_task_retire(100, TRUE);
    compat_worker_test_registers_in_use[0] = 10;
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_register(101));
    COMPAT_WORKER_TEST_CHECK(!mvdm_debug_task_register(101) && GetLastError() == ERROR_ALREADY_EXISTS);
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_register(102));
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_exchange(0, 101));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_registers_in_use[0] == 10);
    compat_worker_test_registers_in_use[0] = 31;
    compat_worker_test_debug_exception_pending = TRUE;
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_exchange(101, 102));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_registers_in_use[0] == 10 && !compat_worker_test_debug_exception_pending);
    compat_worker_test_registers_in_use[0] = 32;
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_exchange(102, 101));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_registers_in_use[0] == 31 && compat_worker_test_debug_exception_pending);
    /* Re-selecting the running task must not roll the live CPU bank back to
     * its earlier suspended snapshot, nor clear its pending exception. */
    compat_worker_test_registers_in_use[0] = 33;
    SetLastError(0x4321);
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_exchange(101, 101));
    COMPAT_WORKER_TEST_CHECK(GetLastError() == 0x4321 && compat_worker_test_registers_in_use[0] == 33 && compat_worker_test_debug_exception_pending);
    COMPAT_WORKER_TEST_CHECK(compat_worker_debug_task_find(101)->registers[0] == 31);
    COMPAT_WORKER_TEST_CHECK(!mvdm_debug_task_exchange(101, 103));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_registers_in_use[0] == 33 && compat_worker_test_debug_exception_pending);
    COMPAT_WORKER_TEST_CHECK(compat_worker_debug_task_find(101)->registers[0] == 31);
    /* A later valid transfer must capture the current live state. */
    compat_worker_test_registers_in_use[0] = 34;
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_exchange(101, 102));
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_exchange(102, 101));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_registers_in_use[0] == 34 && compat_worker_test_debug_exception_pending);
    input[0] = 42;
    COMPAT_WORKER_TEST_CHECK(DpmiSetDebugRegisters(input));
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_exchange(101, 102));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_registers_in_use[0] == 42);
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_register(103));
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_exchange(102, 103));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_registers_in_use[0] == 42);
    mvdm_debug_task_retire(101, FALSE);
    mvdm_debug_task_retire(102, FALSE);
    mvdm_debug_task_retire(103, FALSE);
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_register(101));
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_exchange(0, 101));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_registers_in_use[0] == 42);
    mvdm_debug_task_retire(101, FALSE);
    input[0] = 99;
    input[5] = 0;
    COMPAT_WORKER_TEST_CHECK(DpmiSetDebugRegisters(input));
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_register(104));
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_exchange(0, 104));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_registers_in_use[0] == 0);
    mvdm_debug_task_retire(104, FALSE);
    input[5] = 0x10; /* Only low enable bits govern inheritance. */
    COMPAT_WORKER_TEST_CHECK(DpmiSetDebugRegisters(input));
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_register(105));
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_exchange(0, 105));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_registers_in_use[0] == 0);
    mvdm_debug_task_retire(105, FALSE);
    COMPAT_WORKER_TEST_CHECK(mvdm_debug_task_register(106));
    COMPAT_WORKER_TEST_CHECK(!DpmiSetDebugRegisters(NULL));
    const ULONG clear[6] = {0};
    COMPAT_WORKER_TEST_CHECK(!memcmp(compat_worker_test_registers_in_use, clear, sizeof clear));
    COMPAT_WORKER_TEST_CHECK(!memcmp(compat_worker_debug_task_find(106)->registers, clear, sizeof clear));
    mvdm_debug_task_retire(106, FALSE);
    puts("WOW_DEBUG_CONTEXT_LIFECYCLE_OK alloc_failure=1 bootstrap_rollback=1 broadcast=1 inheritance=1 pending=1 reuse=1");
    puts("COMPAT_DEBUG_REGISTER_READBACK_AND_HANDOFF_PASS");
    return 0;
}
