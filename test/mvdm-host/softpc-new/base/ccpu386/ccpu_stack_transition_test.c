/* Actual production CALLF/RETF/IRET entrypoints, production SAS and descriptor
 * validation. Only the host exception-observation hook is intercepted; no CPU,
 * stack, descriptor, memory or instruction implementation is supplied here. */
#include <stdio.h>
#include <setjmp.h>
#include <insignia.h>
#include <host_def.h>
#include <xt.h>
#include <sas.h>
#include <c_main.h>
#include <c_addr.h>
#include <c_reg.h>
#include <c_bsic.h>
#include <c_debug.h>
#include <c_seg.h>
#include "ntvdm-exe/session/session.h"

extern void sas_init(PHY_ADDR size), sas_term(void), c_cpu_init(void);
extern void phy_w32(IU32 address, IU32 value);
extern void c_cpu_simulate(void);
extern void c_sas_store(IU32 address, IU8 value);
extern ULONG c_getEFLAGS(void);
extern void c_setEFLAGS(ULONG value);
extern void CALLF(IU32 *operand), RETF(IU32 adjustment), IRET(void);
extern void c_sas_storew(IU32 address, IU16 value);
extern IU32 c_sas_dw_at(IU32 address);
extern IU16 c_sas_w_at(IU32 address);
extern IU32 CCPU_save_EIP;

static jmp_buf mvdm_host_ccpu386_test_fault_boundary;
static int mvdm_host_ccpu386_test_expect_fault, mvdm_host_ccpu386_test_fault_vector, mvdm_host_ccpu386_test_fault_error, mvdm_host_ccpu386_test_failures, mvdm_host_ccpu386_test_cases;
static IU32 mvdm_host_ccpu386_test_fault_sp, mvdm_host_ccpu386_test_fault_cpl, mvdm_host_ccpu386_test_fault_ss, mvdm_host_ccpu386_test_fault_cs, mvdm_host_ccpu386_test_fault_ip;

/* No host interception: software INT must reach the original CPU owner. */
BOOL host_swint_hook(IS32 number)
{
    (void)number;
    return FALSE;
}

/* Existing original host fault boundary, before CPU changes mode/delivers an
 * exception. This observes real validation, not a replacement validator. */
BOOL host_exint_hook(IS32 number, IS32 error)
{
    mvdm_host_ccpu386_test_fault_error = error;
    mvdm_host_ccpu386_test_fault_vector = number;
    mvdm_host_ccpu386_test_fault_sp = GET_ESP();
    mvdm_host_ccpu386_test_fault_cpl = GET_CPL();
    mvdm_host_ccpu386_test_fault_ss = GET_SS_SELECTOR();
    mvdm_host_ccpu386_test_fault_cs = GET_CS_SELECTOR();
    mvdm_host_ccpu386_test_fault_ip = GET_EIP();
    if (!mvdm_host_ccpu386_test_expect_fault) {
        fprintf(stderr, "unexpected fault %ld\n", (long)number);
    }
    longjmp(mvdm_host_ccpu386_test_fault_boundary, 1);
    return FALSE;
}

static void mvdm_host_ccpu386_test_descriptor(IU16 selector, IU32 base, IU32 limit, IU32 access, int big)
{
    phy_w32(0x1000 + (selector & ~7), (base << 16) | (limit & 0xffff));
    phy_w32(0x1004 + (selector & ~7), (base & 0xff000000) |
        ((base >> 16) & 0xff) | (access << 8) | (limit & 0xf0000) |
        (big ? 0x400000 : 0));
}

static void mvdm_host_ccpu386_test_prepare(int operand, int target_big, int outer)
{
    int i;
    c_cpu_init();
    SET_PE(1); SET_VM(0); SET_PG(0);
    SET_GDT_BASE(0x1000); SET_GDT_LIMIT(0x100);
    mvdm_host_ccpu386_test_descriptor(8, 0x20000, 0xffff, 0x9b, operand);
    mvdm_host_ccpu386_test_descriptor(16, 0x30000, 0xffff, 0xfb, operand);
    mvdm_host_ccpu386_test_descriptor(24, 0x40000, target_big ? 0x1ffff : 0xffff,
        outer ? 0xf3 : 0x93, target_big);
    mvdm_host_ccpu386_test_descriptor(32, 0x60000, 0xffff, outer ? 0x93 : 0xf3, 0);
    SET_CPL(outer ? 0 : 3);
    load_code_seg(outer ? 8 : 19);
    load_stack_seg(outer ? 32 : 35);
    for (i = 0; i < 6; ++i) {
        if (i != CS_REG && i != SS_REG) SET_SR_SELECTOR(i, 0);
    }
    SET_EIP(0x1234); SET_ESP(0xa5a58000);
    CCPU_save_EIP = 0x1234;
    SET_OPERAND_SIZE(operand); SET_ADDRESS_SIZE(operand);
    SET_POP_DISP(0);
    SET_TR_AR_SUPER(XTND_BUSY_TSS); SET_TR_BASE(0x1800); SET_TR_LIMIT(0x67);
    phy_w32(0x1804, target_big ? 0x18000 : 0x8000);
    c_sas_storew(0x1808, 24);
    mvdm_host_ccpu386_test_fault_vector = 0;
}

static void mvdm_host_ccpu386_test_item(int operand, unsigned index, IU32 value)
{
    IU32 address = 0x68000 + index * (operand ? 4 : 2);
    if (operand) phy_w32(address, value);
    else c_sas_storew(address, (IU16)value);
}

static IU32 mvdm_host_ccpu386_test_read_item(int operand, IU32 address)
{
    return operand ? c_sas_dw_at(address) : c_sas_w_at(address);
}

static void mvdm_host_ccpu386_test_check(int ok, const char *name, int operand, int big)
{
    ++mvdm_host_ccpu386_test_cases;
    if (!ok) {
        ++mvdm_host_ccpu386_test_failures;
        fprintf(stderr, "FAIL %s operand=%d SS=%d ESP=%08lx CPL=%lu fault=%d\n",
            name, operand ? 32 : 16, big ? 32 : 16,
            (unsigned long)GET_ESP(), (unsigned long)GET_CPL(), mvdm_host_ccpu386_test_fault_vector);
    }
}

static void mvdm_host_ccpu386_test_call_case(int operand, int big, int tss32, int bad)
{
    IU32 destination[2] = {0, 43};
    IU32 new_sp = tss32 ? 0x18000 : 0x8000;
    IU32 stack_offset = big ? new_sp : (new_sp & 0xffffu);
    IU32 step = operand ? 4 : 2;
    mvdm_host_ccpu386_test_prepare(operand, big, 0);
    /* TSS determines the loaded ESP; SS.B controls subsequent addressing.
     * A large byte-granular limit admits the full TSS pointer preflight,
     * while a 16-bit stack still writes through its low SP. */
    mvdm_host_ccpu386_test_descriptor(24, 0x40000, 0x1ffff, 0x93, big);
    SET_TR_AR_SUPER(tss32 ? XTND_BUSY_TSS : BUSY_TSS);
    if (tss32) {
        phy_w32(0x1804, new_sp); c_sas_storew(0x1808, 24);
    } else {
        c_sas_storew(0x1802, (IU16)new_sp); c_sas_storew(0x1804, 24);
    }
    /* DPL3 gate to ring0 code, two parameters, 16/32 gate width. */
    phy_w32(0x1028, (8u << 16) | 0x2345);
    phy_w32(0x102c, ((operand ? 0xecu : 0xe4u) << 8) | 2);
    mvdm_host_ccpu386_test_item(operand, 0, 0x4567); mvdm_host_ccpu386_test_item(operand, 1, 0x5678);
    if (bad == 1) mvdm_host_ccpu386_test_descriptor(24, 0x40000, 0xffff, 0x13, big);
    if (bad == 2) { /* frame exceeds target stack */
        if (tss32) phy_w32(0x1804, 4);
        else c_sas_storew(0x1802, 4);
    }
    mvdm_host_ccpu386_test_expect_fault = bad;
    if (!setjmp(mvdm_host_ccpu386_test_fault_boundary)) CALLF(destination);
    if (bad) {
        int expected_error = bad == 1 ? 24 : 0;
#ifdef SPC486
        expected_error = 24;
#endif
        mvdm_host_ccpu386_test_check(mvdm_host_ccpu386_test_fault_vector == 12 && mvdm_host_ccpu386_test_fault_error == expected_error && mvdm_host_ccpu386_test_fault_cpl == 3 && mvdm_host_ccpu386_test_fault_ss == 35 &&
            mvdm_host_ccpu386_test_fault_sp == 0xa5a58000 && mvdm_host_ccpu386_test_fault_cs == 19 && mvdm_host_ccpu386_test_fault_ip == 0x1234,
            "CALL fault-before-commit", operand, big);
        return;
    }
    mvdm_host_ccpu386_test_check(!mvdm_host_ccpu386_test_fault_vector && GET_CPL() == 0 && GET_SS_SELECTOR() == 24 &&
        GET_EIP() == 0x2345 && GET_ESP() ==
        (big ? new_sp - 6 * step :
            (new_sp & 0xffff0000u) | ((new_sp - 6 * step) & 0xffffu)) &&
        mvdm_host_ccpu386_test_read_item(operand, 0x40000 + stack_offset - 6 * step) == 0x1234 &&
        c_sas_w_at(0x40000 + stack_offset - 5 * step) == 19 &&
        mvdm_host_ccpu386_test_read_item(operand, 0x40000 + stack_offset - 4 * step) == 0x4567 &&
        mvdm_host_ccpu386_test_read_item(operand, 0x40000 + stack_offset - 3 * step) == 0x5678 &&
        mvdm_host_ccpu386_test_read_item(operand, 0x40000 + stack_offset - 2 * step) ==
            (operand ? 0xa5a58000 : 0x8000) &&
        c_sas_w_at(0x40000 + stack_offset - step) == 35,
        tss32 ? "CALL frame TSS32" : "CALL frame TSS16", operand, big);
}

static void mvdm_host_ccpu386_test_interrupt_case(int operand, int big, int tss32, int bad)
{
    IU32 new_sp = tss32 ? 0x18000 : 0x8000;
    IU32 step = operand ? 4 : 2;
    IU32 frame = 0x40000 + (big ? new_sp : new_sp & 0xffffu) - 5 * step;
    mvdm_host_ccpu386_test_prepare(operand, big, 0);
    mvdm_host_ccpu386_test_descriptor(24, 0x40000, 0x1ffff, 0x93, big);
    SET_TR_AR_SUPER(tss32 ? XTND_BUSY_TSS : BUSY_TSS);
    if (tss32) {
        phy_w32(0x1804, new_sp); c_sas_storew(0x1808, 24);
    } else {
        c_sas_storew(0x1802, (IU16)new_sp); c_sas_storew(0x1804, 24);
    }
    SET_IDT_BASE(0x2000); SET_IDT_LIMIT(0x407);
    phy_w32(0x2400, (8u << 16) | 0x2345);
    phy_w32(0x2404, (operand ? 0xeeu : 0xe6u) << 8);
    /* Execute INT 80 through the original decoder; its destination contains
     * the existing D6 FE stop BOP. Neither instruction is emulated here. */
    c_sas_store(0x31234, 0xcd); c_sas_store(0x31235, 0x80);
    c_sas_store(0x22345, 0xd6); c_sas_store(0x22346, 0xfe);
    SET_CPL(0); c_setEFLAGS(2); SET_CPL(3);
    if (bad == 1) mvdm_host_ccpu386_test_descriptor(24, 0x40000, 0x1ffff, 0x13, big);
    if (bad == 2) {
        if (tss32) phy_w32(0x1804, 4);
        else c_sas_storew(0x1802, 4);
    }
    mvdm_host_ccpu386_test_expect_fault = bad;
    if (!setjmp(mvdm_host_ccpu386_test_fault_boundary)) c_cpu_simulate();
    if (bad) {
        int expected_error = bad == 1 ? 24 : 0;
#ifdef SPC486
        expected_error = 24;
#endif
        mvdm_host_ccpu386_test_check(mvdm_host_ccpu386_test_fault_vector == 12 && mvdm_host_ccpu386_test_fault_error == expected_error &&
            mvdm_host_ccpu386_test_fault_cpl == 3 && mvdm_host_ccpu386_test_fault_ss == 35 && mvdm_host_ccpu386_test_fault_sp == 0xa5a58000 &&
            mvdm_host_ccpu386_test_fault_cs == 19 && mvdm_host_ccpu386_test_fault_ip == 0x1234,
            "INT fault-before-commit", operand, big);
        return;
    }
    mvdm_host_ccpu386_test_check(!mvdm_host_ccpu386_test_fault_vector && GET_CPL() == 0 && GET_CS_SELECTOR() == 8 &&
        GET_SS_SELECTOR() == 24 && GET_EIP() == 0x2347 &&
        GET_ESP() == new_sp - 5 * step && c_getEFLAGS() == 2 &&
        mvdm_host_ccpu386_test_read_item(operand, frame) == 0x1236 &&
        c_sas_w_at(frame + step) == 19 &&
        mvdm_host_ccpu386_test_read_item(operand, frame + 2 * step) == 2 &&
        mvdm_host_ccpu386_test_read_item(operand, frame + 3 * step) == (operand ? 0xa5a58000 : 0x8000) &&
        c_sas_w_at(frame + 4 * step) == 35,
        tss32 ? "INT frame TSS32" : "INT frame TSS16", operand, big);
}

static void mvdm_host_ccpu386_test_return_case(int operand, int big, int interrupt, int bad)
{
    IU32 new_sp = operand ? 0x12348000 : 0x8000;
    /* XP IRET/RETF restore SP or ESP by the return frame operand width.
     * RETF parameter disposal below still uses the destination stack width. */
    IU32 wanted = operand ? new_sp : 0xa5a58000;
    unsigned stack_index;
    mvdm_host_ccpu386_test_prepare(operand, big, 1);
    if (big) mvdm_host_ccpu386_test_descriptor(24, 0x40000, 0x1ffff, 0xf3, 1);
    /* Use a byte-granular bounded stack in the ordinary positive cases. */
    if (big && operand) {
        new_sp = 0x18000; wanted = new_sp;
    }
    mvdm_host_ccpu386_test_item(operand, 0, 0x2345); mvdm_host_ccpu386_test_item(operand, 1, 19);
    if (interrupt) { mvdm_host_ccpu386_test_item(operand, 2, 2); stack_index = 3; }
    else { mvdm_host_ccpu386_test_item(operand, 2, 0x4567); mvdm_host_ccpu386_test_item(operand, 3, 0x5678); stack_index = 4; }
    mvdm_host_ccpu386_test_item(operand, stack_index, new_sp);
    mvdm_host_ccpu386_test_item(operand, stack_index + 1, 27);
    if (bad == 1) mvdm_host_ccpu386_test_descriptor(24, 0x40000, 0xffff, 0xf1, big); /* readonly SS */
    if (bad == 2) mvdm_host_ccpu386_test_descriptor(16, 0x30000, 0x1000, 0xfb, operand);
    mvdm_host_ccpu386_test_expect_fault = bad;
    if (!setjmp(mvdm_host_ccpu386_test_fault_boundary)) {
        if (interrupt) IRET(); else RETF(2 * (operand ? 4 : 2));
    }
    if (bad) {
        mvdm_host_ccpu386_test_check(mvdm_host_ccpu386_test_fault_vector == 13 && mvdm_host_ccpu386_test_fault_cpl == 0 && mvdm_host_ccpu386_test_fault_ss == 32 &&
            mvdm_host_ccpu386_test_fault_sp == 0xa5a58000 && mvdm_host_ccpu386_test_fault_cs == 8 && mvdm_host_ccpu386_test_fault_ip == 0x1234,
            interrupt ? "IRET fault" : "RETF fault",
            operand, big);
        return;
    }
    if (!interrupt) {
        IU32 adjustment = 2 * (operand ? 4 : 2);
        wanted = big ? wanted + adjustment :
            (wanted & 0xffff0000u) | ((wanted + adjustment) & 0xffffu);
    }
    mvdm_host_ccpu386_test_check(!mvdm_host_ccpu386_test_fault_vector && GET_CPL() == 3 && GET_SS_SELECTOR() == 27 &&
        GET_EIP() == 0x2345 && GET_ESP() == wanted &&
        (!interrupt || (!GET_IF() && !GET_NT() && !GET_VM())),
        interrupt ? "IRET outer" : "RETF outer adjustment", operand, big);
}

extern void JMPF(IU32 *operand);

static void mvdm_host_ccpu386_test_task_case(int wide, int call, int data, int global, int trap)
{
    IU32 target[2] = {0, 48};
    IU32 addr = data ? 0x45000 : 0x21300;
    IU32 dr7 = (data ? 0x10000 : 0) | (global ? 2 : 1);
    IU32 status = 8 | (trap ? 0x8000 : 0);
    int i;
    /* Outgoing 386 TSS at 1800h, incoming 286 or 386 TSS at 1900h. */
    ++mvdm_host_ccpu386_test_cases;
    mvdm_host_ccpu386_test_prepare(wide, 0, 1);
    SET_TR_SELECTOR(40);
    mvdm_host_ccpu386_test_descriptor(40, 0x1800, 0x67, 0x8b, 0);
    mvdm_host_ccpu386_test_descriptor(48, 0x1900, 0x67, wide ? 0x89 : 0x81, 0);
    for (i = 0; i < 0x68; i += 4) phy_w32(0x1900 + i, 0);
    c_sas_storew(0x1900 + (wide ? 0x20 : 0x0e), 0x1300);
    c_sas_storew(0x1900 + (wide ? 0x24 : 0x10), 2);
    c_sas_storew(0x1900 + (wide ? 0x38 : 0x1a), 0x8000);
    c_sas_storew(0x1900 + (wide ? 0x4c : 0x24), 8);
    c_sas_storew(0x1900 + (wide ? 0x50 : 0x26), 32);
    c_sas_store(0x1964, (IU8)trap);
    SET_DR(0, addr); SET_DR(6, 8); SET_DR(7, dr7);
    setup_breakpoints();
    debug_exception_pending = FALSE;
    mvdm_host_ccpu386_test_expect_fault = 0;
    if (setjmp(mvdm_host_ccpu386_test_fault_boundary)) { ++mvdm_host_ccpu386_test_failures; return; }
    if (call) CALLF(target); else JMPF(target);
    if (GET_TR_SELECTOR() != 48 || GET_EIP() != 0x1300 ||
        GET_DR(7) != (dr7 & ~1u) || GET_DR(6) != status ||
        !!debug_exception_pending != trap) ++mvdm_host_ccpu386_test_failures;
    debug_exception_pending = FALSE;
    if (data) check_for_data_exception(addr, D_W, D_BYTE);
    else check_for_inst_exception(addr);
    if (!!debug_exception_pending != global || GET_DR(6) != (status | global)) {
        fprintf(stderr, "breakpoint mismatch wide=%d call=%d data=%d global=%d trap=%d\n",
            wide, call, data, global, trap);
        ++mvdm_host_ccpu386_test_failures;
    }
    SET_DR(7, 0); setup_breakpoints();
    debug_exception_pending = FALSE;
}

int main(void)
{
    ntvdm_exe_session owner;
    int operand, big, bad;
    ntvdm_exe_session_initialize(&owner, 1);
    if (!ntvdm_exe_session_activate(&owner) || !ntvdm_exe_session_thread_bind(&owner)) return 2;
    sas_init(0x200000);
    for (operand = 0; operand < 2; ++operand)
        for (big = 0; big < 2; ++big)
            for (bad = 0; bad < 3; ++bad) {
                mvdm_host_ccpu386_test_call_case(operand, big, 0, bad);
                mvdm_host_ccpu386_test_call_case(operand, big, 1, bad);
                mvdm_host_ccpu386_test_interrupt_case(operand, big, 0, bad);
                mvdm_host_ccpu386_test_interrupt_case(operand, big, 1, bad);
                mvdm_host_ccpu386_test_return_case(operand, big, 0, bad);
                mvdm_host_ccpu386_test_return_case(operand, big, 1, bad);
            }
    for (int wide = 0; wide <= 1; ++wide)
        for (int trap = 0; trap <= wide; ++trap)
            for (int call = 0; call <= 1; ++call)
                for (int data = 0; data <= 1; ++data)
                    for (int global = 0; global <= 1; ++global)
                        mvdm_host_ccpu386_test_task_case(wide, call, data, global, trap);
    sas_term();
    (void)session_thread_unbind(&owner);
    (void)ntvdm_exe_session_dispose_with_reason(&owner,NULL,NULL);
    fprintf(stderr, "CCPU_STACK_PROFILE cases=%d failures=%d\n", mvdm_host_ccpu386_test_cases, mvdm_host_ccpu386_test_failures);
    return mvdm_host_ccpu386_test_failures ? 1 : 0;
}
