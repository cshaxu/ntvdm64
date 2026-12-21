/* Exercise Compat with a bounded CPU provider double. */
#include <stdio.h>
#include "compat/include/mvdm_cpu_access.h"
enum { TEST_MVDM_CPU_ACCESS_USER = 0x2 };
#include "compat/include/mvdm_softpc_effective_address.h"

void mvdm_keyboard_reset_pending_irq(int pending);
void retrieve_descr_fields(BYTE *rights, ULONG *base, ULONG *limit, ULONG address);
static BOOL fail_debug_allocation;
static LPVOID WINAPI test_debug_heap_alloc(HANDLE heap, DWORD flags, SIZE_T bytes);
#define HeapAlloc test_debug_heap_alloc
#include "../../src/compat/private/dbg_registers.c"
#undef HeapAlloc

static LPVOID WINAPI test_debug_heap_alloc(HANDLE heap, DWORD flags, SIZE_T bytes)
{
    if (fail_debug_allocation) return NULL;
    return HeapAlloc(heap, flags, bytes);
}

static struct { ULONG base, limit; USHORT AR; } supplied;
static int outside, copy_ok = 1, copies, applies;
static uint32_t copied_address, copied_size;
static ULONG registers_in_use[6];
static BOOL debug_exception_pending;
static void apply_debug(const ULONG *registers)
{
    ++applies;
    memcpy(registers_in_use, registers, sizeof(registers_in_use));
}
static void restore_debug(const ULONG *registers, BOOL pending)
{
    memcpy(registers_in_use, registers, sizeof(registers_in_use));
    debug_exception_pending = pending;
}
static void capture_debug(ULONG *registers, BOOL *pending)
{
    memcpy(registers, registers_in_use, sizeof(registers_in_use));
    *pending = debug_exception_pending;
}
static ULONG table_address = 0x100, memory_size = 0x200000;
static unsigned translations;
static int paging, mapping_ok = 1, decodes, supervisor_only;
static unsigned int current_cpl;
static int c_getPG(void) { return paging; }
static int c_getVM(void) { return 0; }
static unsigned int c_getCPL(void) { return current_cpl; }
static ULONG c_sas_memory_size(void) { return memory_size; }
static int xtrn2phy(ULONG address, unsigned char access, ULONG *physical)
{
    ++translations;
    *physical = address;
    return mapping_ok && !(supervisor_only && address >= 0x1000 && (access & TEST_MVDM_CPU_ACCESS_USER));
}

static BOOL selector_outside_GDT_LDT(USHORT selector, ULONG *address)
{
    (void)selector;
    *address = table_address;
    return outside;
}
static void descriptor_fields(ULONG address, ULONG *base, ULONG *limit, USHORT *access)
{
    (void)address;
    ++decodes;
    *base = supplied.base;
    *limit = supplied.limit;
    *access = supplied.AR;
}
static int copy_from(uint32_t address, uint8_t *bytes,
    uint32_t count)
{
    /* The CPU provider owns data permissions. Refuse before publishing. */
    if (paging && supervisor_only && current_cpl == 3 && address >= 0x1000) return 0;
    ++copies;
    copied_address = address;
    copied_size = count;
    if (!copy_ok) return 0;
    memset(bytes, 0x5a, count);
    return 1;
}
static USHORT supplied_msw;
static ULONG supplied_flags;
static int irq_sequence;
static USHORT c_getMSW(void) { return supplied_msw; }
static ULONG c_getEFLAGS(void) { return supplied_flags; }
static BOOL host_DelayHwInterrupt(int irq, int count, ULONG delay)
{
    irq_sequence = (irq == 1 && count == 0 && delay == 0xffffffff &&
        irq_sequence == 0) ? 1 : -1;
    return TRUE;
}
static void ica_hw_interrupt_cancel(ULONG adapter, ULONG line)
{
    irq_sequence = (adapter == 0 && line == 1 && irq_sequence == 1) ? 2 : -1;
}

static const mvdm_cpu_access *test_cpu(void)
{
    static const mvdm_cpu_access cpu = {
        .capture_debug = capture_debug,
        .restore_debug = restore_debug,
        .apply_debug = apply_debug,
        .memory_size = c_sas_memory_size,
        .paging = c_getPG,
        .virtual_mode = c_getVM,
        .privilege = c_getCPL,
        .selector_outside = selector_outside_GDT_LDT,
        .descriptor_fields = descriptor_fields,
        .translate = xtrn2phy,
        .copy_memory_from = copy_from,
        .machine_status = c_getMSW,
        .flags = c_getEFLAGS,
        .delay_interrupt = host_DelayHwInterrupt,
        .cancel_interrupt = ica_hw_interrupt_cancel
    };
    return &cpu;
}

#define CHECK(x) do { if (!(x)) { printf("FAIL line=%d\n", __LINE__); return 1; } } while (0)
int main(void)
{
    CHECK(mvdm_cpu_access_install(test_cpu()));
    ULONG output[6], input[6] = {10,11,12,13,16,17};
    mvdm_keyboard_reset_pending_irq(0);
    CHECK(irq_sequence == 0);
    mvdm_keyboard_reset_pending_irq(1);
    CHECK(irq_sequence == 2);
    {
        ULONG base, limit, access, address;
        BYTE rights[3] = {0x12, 0, 0x34};
        supplied.base = 0x12345000; supplied.limit = 0x23456; supplied.AR = 0x1f2;
        retrieve_descr_fields(&rights[1], &base, &limit, 0x80);
        CHECK(base == supplied.base && rights[1] == 0xf2 && limit == supplied.limit);
        CHECK(rights[0] == 0x12 && rights[2] == 0x34);
        supplied.limit = 0xaabcdfff;
        retrieve_descr_fields(&rights[1], &base, &limit, 0x80);
        CHECK(limit == supplied.limit && base == supplied.base);
        supplied.limit = 0x23456;
        CHECK(mvdm_softpc_protected_segment(8, &base, &limit, &access));
        CHECK(base == supplied.base && limit == supplied.limit && access == supplied.AR);
        CHECK(!mvdm_softpc_protected_segment(8, NULL, &limit, &access));
        supplied_msw = 0; supplied_flags = 0;
        CHECK(mvdm_softpc_effective_address(0x1234, 0x20, &address) && address == 0x12360);
        supplied_msw = 1; supplied_flags = 0x20000;
        CHECK(mvdm_softpc_effective_address(0x1234, 0x20, &address) && address == 0x12360);
        supplied_flags = 0;
        CHECK(mvdm_softpc_effective_address(8, 0x20, &address) && address == supplied.base + 0x20);
        outside = 1;
        CHECK(!mvdm_softpc_effective_address(8, 0x20, &address));
        outside = 0;
        supplied_msw = 0;
        copies = decodes = 0;
    }
    supplied.base = 0x1000; supplied.limit = 0xffff; supplied.AR = 0x92;
    CHECK(mvdm_debugger_read_debug_registers(8, 0x20, output));
    CHECK(copies == 1 && copied_address == 0x1020 && copied_size == 24);
    CHECK(output[0] == 0x5a5a5a5a && output[5] == 0x5a5a5a5a);
    copies = 0;
    CHECK(!mvdm_debugger_read_debug_registers(0, 0, output));
    CHECK(!mvdm_debugger_read_debug_registers(3, 0, output));
    CHECK(!mvdm_debugger_read_debug_registers(8, 0, NULL));
    outside = 1;
    CHECK(!mvdm_debugger_read_debug_registers(8, 0, output));
    outside = 0;
    supplied.AR = 0x12; /* not present */
    CHECK(!mvdm_debugger_read_debug_registers(8, 0, output));
    supplied.AR = 0x82; /* system descriptor */
    CHECK(!mvdm_debugger_read_debug_registers(8, 0, output));
    supplied.AR = 0x98; /* execute-only code */
    CHECK(!mvdm_debugger_read_debug_registers(8, 0, output));
    supplied.AR = 0x92; supplied.limit = 22;
    CHECK(!mvdm_debugger_read_debug_registers(8, 0, output));
    CHECK(copies == 0);
    supplied.limit = 23;
    CHECK(mvdm_debugger_read_debug_registers(8, 0, output));
    supplied.AR = 0x96; supplied.limit = 0x100; /* expand down */
    CHECK(!mvdm_debugger_read_debug_registers(8, 0x100, output));
    CHECK(mvdm_debugger_read_debug_registers(8, 0x101, output));
    CHECK(!mvdm_debugger_read_debug_registers(8, 0xfff0, output));
    supplied.AR = 0x4096; /* 32-bit expand-down upper bound */
    CHECK(mvdm_debugger_read_debug_registers(8, 0xfff0, output));
    supplied.AR = 0x9a; supplied.limit = 0xffff; /* readable code */
    CHECK(mvdm_debugger_read_debug_registers(8, 0, output));
    supplied.base = 0xfffffff0;
    CHECK(!mvdm_debugger_read_debug_registers(8, 0, output));
    supplied.base = 0x1000; copy_ok = 0;
    CHECK(!mvdm_debugger_read_debug_registers(8, 0, output));
    decodes = 0; copy_ok = 1;
    table_address = UINT32_MAX - 6;
    CHECK(!mvdm_debugger_read_debug_registers(8, 0, output));
    table_address = memory_size - 7;
    CHECK(!mvdm_debugger_read_debug_registers(8, 0, output));
    table_address = 0x100; paging = 1; mapping_ok = 0;
    CHECK(!mvdm_debugger_read_debug_registers(8, 0, output));
    CHECK(decodes == 0); /* No faulting decoder before failed preflight. */
    mapping_ok = 1;
    translations = 0;
    CHECK(mvdm_debugger_read_debug_registers(8, 0, output));
    CHECK(decodes == 1 && translations == 8);
    /* Descriptor lookup is supervisory; the supplied register block obeys
     * the current CPL's paging permission, as in the original CCPU. */
    supervisor_only = 1;
    current_cpl = 0;
    CHECK(mvdm_debugger_read_debug_registers(8, 0, output));
    current_cpl = 3;
    copies = 0;
    CHECK(!mvdm_debugger_read_debug_registers(8, 0, output) && copies == 0);
    supervisor_only = 0;
    CHECK(mvdm_debugger_read_debug_registers(8, 0, output));
    current_cpl = 0;
    CHECK(!ThreadSetDebugContext(NULL) && applies == 0);
    CHECK(ThreadSetDebugContext(input) && applies == 1);
    CHECK(memcmp(registers_in_use, input, sizeof(registers_in_use)) == 0);
    CHECK(!mvdm_debug_task_register(0));
    fail_debug_allocation = TRUE;
    CHECK(!mvdm_debug_task_register(100) && GetLastError() == ERROR_NOT_ENOUGH_MEMORY);
    CHECK(!mvdm_debug_task_exchange(0, 100) && GetLastError() == ERROR_INVALID_STATE);
    fail_debug_allocation = FALSE;
    registers_in_use[0] = 88;
    CHECK(mvdm_debug_task_register(100));
    mvdm_debug_task_retire(100, TRUE);
    registers_in_use[0] = 10;
    CHECK(mvdm_debug_task_register(101));
    CHECK(!mvdm_debug_task_register(101) && GetLastError() == ERROR_ALREADY_EXISTS);
    CHECK(mvdm_debug_task_register(102));
    CHECK(mvdm_debug_task_exchange(0, 101));
    CHECK(registers_in_use[0] == 10);
    registers_in_use[0] = 31;
    debug_exception_pending = TRUE;
    CHECK(mvdm_debug_task_exchange(101, 102));
    CHECK(registers_in_use[0] == 10 && !debug_exception_pending);
    registers_in_use[0] = 32;
    CHECK(mvdm_debug_task_exchange(102, 101));
    CHECK(registers_in_use[0] == 31 && debug_exception_pending);
    /* Re-selecting the running task must not roll the live CPU bank back to
     * its earlier suspended snapshot, nor clear its pending exception. */
    registers_in_use[0] = 33;
    SetLastError(0x4321);
    CHECK(mvdm_debug_task_exchange(101, 101));
    CHECK(GetLastError() == 0x4321 && registers_in_use[0] == 33 && debug_exception_pending);
    CHECK(debug_task_find(101)->registers[0] == 31);
    CHECK(!mvdm_debug_task_exchange(101, 103));
    CHECK(registers_in_use[0] == 33 && debug_exception_pending);
    CHECK(debug_task_find(101)->registers[0] == 31);
    /* A later valid transfer must capture the current live state. */
    registers_in_use[0] = 34;
    CHECK(mvdm_debug_task_exchange(101, 102));
    CHECK(mvdm_debug_task_exchange(102, 101));
    CHECK(registers_in_use[0] == 34 && debug_exception_pending);
    input[0] = 42;
    CHECK(ThreadSetDebugContext(input));
    CHECK(mvdm_debug_task_exchange(101, 102));
    CHECK(registers_in_use[0] == 42);
    CHECK(mvdm_debug_task_register(103));
    CHECK(mvdm_debug_task_exchange(102, 103));
    CHECK(registers_in_use[0] == 42);
    mvdm_debug_task_retire(101, FALSE);
    mvdm_debug_task_retire(102, FALSE);
    mvdm_debug_task_retire(103, FALSE);
    CHECK(mvdm_debug_task_register(101));
    CHECK(mvdm_debug_task_exchange(0, 101));
    CHECK(registers_in_use[0] == 42);
    mvdm_debug_task_retire(101, FALSE);
    input[0] = 99;
    input[5] = 0;
    CHECK(ThreadSetDebugContext(input));
    CHECK(mvdm_debug_task_register(104));
    CHECK(mvdm_debug_task_exchange(0, 104));
    CHECK(registers_in_use[0] == 0);
    mvdm_debug_task_retire(104, FALSE);
    input[5] = 0x10; /* Only low enable bits govern inheritance. */
    CHECK(ThreadSetDebugContext(input));
    CHECK(mvdm_debug_task_register(105));
    CHECK(mvdm_debug_task_exchange(0, 105));
    CHECK(registers_in_use[0] == 0);
    mvdm_debug_task_retire(105, FALSE);
    puts("WOW_DEBUG_CONTEXT_LIFECYCLE_OK alloc_failure=1 bootstrap_rollback=1 broadcast=1 inheritance=1 pending=1 reuse=1");
    puts("COMPAT_DEBUG_REGISTER_SPAN_AND_HANDOFF_PASS");
    return 0;
}
