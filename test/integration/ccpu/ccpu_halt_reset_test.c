#include "compat/runtime/thread_lifecycle_interface.h"
#include <stdint.h>
#include <stdlib.h>
#include <windows.h>
#include "ntvdm-exe/session/session.h"
#include "ntvdm-exe/softpc/mvdm_softpc_guest_memory.h"
#include "compat/include/mvdm_softpc_ccpu_wait.h"
#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/vm/mvdm_vm_bridge_interface.h"
#include "ntvdm-exe/softpc/mvdm_dpmi_binding.h"

typedef int IBOOL;
typedef unsigned long IUH;
#include "../../../src/mvdm-host/softpc.new/base/ccpu386/cpuint_c.h"

/* Formal original CCPU/SAS providers, not replacement decode/reset bodies. */
extern void *setup_global_data_ptr(void);
extern void setup_vga_globals(void);
extern void sas_init(uint32_t);
extern void sas_term(void);
extern void c_cpu_init(void);
extern void c_cpu_simulate(void);
extern void c_cpu_interrupt(enum CPU_INT_TYPE, unsigned short);
extern uint32_t c_cpu_q_ev_get_count(void);
extern void InitPerfCounter(void);
extern void q_event_init(void);
extern LONGLONG add_q_event_t(void (*)(long), unsigned long, long);
static volatile LONG quick_fired;
static HANDLE irq_ready;
static int irq_case;
extern ULONG DelayIrqLine;
extern void ica_outb(unsigned short, unsigned char), ica_inb(unsigned short, unsigned char *);
extern void ica_hw_interrupt(uint32_t, uint32_t, long), ica_clear_int(uint32_t, uint32_t);
static void halt_quick(long param)
{
    InterlockedExchange(&quick_fired, param);
    /* Ensure the producer finishes the line transition before HLT checks IF. */
    if (irq_ready && WaitForSingleObject(irq_ready, 3000) != WAIT_OBJECT_0)
        ExitProcess(71);
}
extern void c_setIP(unsigned short);
extern unsigned short c_getAX(void);
extern void c_sas_stores(uint32_t, unsigned char *, uint32_t);
extern unsigned char *c_GetPhyAdd(uint32_t);
extern int debug_exception_pending;
extern void ica0_init(void), ica1_init(void);
extern void InitializeIcaLock(void);
extern int ica_intack(uint32_t *hook);
extern uint32_t CCPU_DR[8];
extern void MOV_DR(uint32_t, uint32_t);
extern void c_setGDT_BASE_LIMIT(uint32_t, uint16_t);
extern void c_setIDT_BASE_LIMIT(uint32_t, uint16_t);
extern void c_setTR_SELECTOR(uint16_t);
extern void c_setTR_BASE_LIMIT_AR(uint32_t, uint32_t, uint16_t);
extern int c_setCS(uint16_t);
extern int c_setSS(uint16_t);
extern int c_setDS(uint16_t);
extern void c_setSP(uint16_t);
extern void c_setCR3(uint32_t);
extern void c_setPG(int);
extern void c_setPE(int);

static volatile uint32_t halt_quick_count_before_reset;

static int debug_task_switch(int trap, int prior_bt)
{
    /* Synthetic protected-mode machine: the original far JMP loads a 386
     * TSS with either T bit value. The original IDT path must deliver #DB once
     * before the first new-task instruction, despite sticky DR6.BT. */
    unsigned char gdt[] = {
        0,0,0,0,0,0,0,0,
        0xff,0xff,0,0,0x0f,0x9b,0,0,
        0xff,0xff,0,0,0,0x93,0,0,
        0x67,0,0,0x60,0,0x8b,0,0,
        0x67,0,0,0x70,0,0x89,0,0};
    unsigned char gate[] = {0x00,0x11,0x08,0,0,0x8e,0,0};
    unsigned char jump[] = {0xea,0,0,0x20,0};
    unsigned char handler[] = {
        0xff,0x06,0x06,0x03,             /* inc word [0306] */
        0x83,0x3e,0x06,0x03,0x01,       /* cmp word [0306],1 */
        0x75,0x09,                       /* jne failure */
        0x83,0x3e,0x08,0x03,0x00,       /* cmp word [0308],0 */
        0x75,0x02,0x66,0xcf,             /* jne failure; iretd */
        0xb8,0xad,0xde,0xd6,0xfe};
    unsigned char task[] = {0xff,0x06,0x08,0x03,
        0x90,0x90,0xb8,0xef,0xbe,0xd6,0xfe};
    unsigned char *tss;
    c_cpu_init();
    CopyMemory(c_GetPhyAdd(0x1000), gdt, sizeof(gdt));
    ZeroMemory(c_GetPhyAdd(0x6000), 0x2000);
    ZeroMemory(c_GetPhyAdd(0x9000), 16);
    CopyMemory(c_GetPhyAdd(0x9008), gate, sizeof(gate));
    CopyMemory(c_GetPhyAdd(0xf1000), jump, sizeof(jump));
    CopyMemory(c_GetPhyAdd(0xf1100), handler, sizeof(handler));
    CopyMemory(c_GetPhyAdd(0xf1300), task, sizeof(task));
    ZeroMemory(c_GetPhyAdd(0x306), 4);
    tss = c_GetPhyAdd(0x7000);
    *(ULONG *)(tss + 0x20) = 0x1300;
    *(ULONG *)(tss + 0x24) = 2;
    *(ULONG *)(tss + 0x38) = 0x800;
    *(USHORT *)(tss + 0x48) = 0x10;
    *(USHORT *)(tss + 0x4c) = 8;
    *(USHORT *)(tss + 0x50) = 0x10;
    *(USHORT *)(tss + 0x54) = 0x10;
    tss[0x64] = (unsigned char)trap;
    /* A previous BT report neither requests nor suppresses a new trap. */
    if (prior_bt) MOV_DR(6, 0x8000);
    c_setGDT_BASE_LIMIT(0x1000, sizeof(gdt) - 1);
    c_setIDT_BASE_LIMIT(0x9000, 15);
    c_setPE(1);
    c_setCS(8);
    c_setSS(0x10);
    c_setDS(0x10);
    c_setSP(0x800);
    c_setTR_SELECTOR(0x18);
    c_setTR_BASE_LIMIT_AR(0x6000, 0x67, 0x8b);
    c_setIP(0x1000);
    c_cpu_simulate();
    return c_getAX() == 0xbeef && *c_GetPhyAdd(0x306) == trap &&
        *c_GetPhyAdd(0x308) == 1 && !!(CCPU_DR[6] & 0x8000) == (trap || prior_bt) &&
        !debug_exception_pending;
}

static int debug_descriptor_preflight(void)
{
    ULONG output[6], base, limit;
    USHORT rights;
    const compat_guest_memory_cpu_access *cpu = compat_guest_memory_cpu_access_current();
    BYTE entry[8];
    unsigned char descriptor[] = {0xff,0xff,0x00,0x20,0x00,0x92,0x00,0x00};
    c_cpu_init();
    if (cpu->copy_memory_from(0x200008, entry, sizeof entry)) return 0;
    c_setGDT_BASE_LIMIT(0x1000, 15);
    CopyMemory(c_GetPhyAdd(0x1008), descriptor, sizeof(descriptor));
    FillMemory(c_GetPhyAdd(0x2000), sizeof(output), 0x5a);
    if (!cpu->copy_memory_from(0x1008, entry, sizeof entry) || memcmp(entry, descriptor, sizeof entry)) return 0;
    cpu->descriptor_fields(0x1008, &base, &limit, &rights);
    if (base != 0x2000 || limit != 0xffff || !cpu->copy_memory_from(base, (BYTE *)output, sizeof output) ||
        output[0] != 0x5a5a5a5a || output[5] != 0x5a5a5a5a) return 0;
    ZeroMemory(c_GetPhyAdd(0x4000), 0x2000);
    c_setCR3(0x4000);
    c_setPE(1);
    c_setPG(1);
    /* Missing PDE and PTE must each refuse the descriptor read. */
    if (cpu->copy_memory_from(0x1008, entry, sizeof entry)) return 0;
    *(ULONG *)c_GetPhyAdd(0x4000) = 0x5007;
    if (cpu->copy_memory_from(0x1008, entry, sizeof entry)) return 0;
    *(ULONG *)c_GetPhyAdd(0x5004) = 0x1007;
    if (!cpu->copy_memory_from(0x1008, entry, sizeof entry) || memcmp(entry, descriptor, sizeof entry)) return 0;
    cpu->descriptor_fields(0x1008, &base, &limit, &rights);
    if (base != 0x2000 || limit != 0xffff) return 0;
    /* Descriptor exists, but the payload page is absent. */
    FillMemory(output, sizeof(output), 0xa5);
    if (cpu->copy_memory_from(base, (BYTE *)output, sizeof output) ||
        output[0] != 0xa5a5a5a5 || output[5] != 0xa5a5a5a5) return 0;
    *(ULONG *)c_GetPhyAdd(0x5008) = 0x2007;
    if (!cpu->copy_memory_from(base, (BYTE *)output, sizeof output) ||
        output[0] != 0x5a5a5a5a || output[5] != 0x5a5a5a5a) return 0;
    /* First payload page exists; the second half must not be zero-filled. */
    FillMemory(output, sizeof(output), 0xa5);
    if (cpu->copy_memory_from(base + 0xff8, (BYTE *)output, sizeof output) ||
        output[0] != 0xa5a5a5a5 || output[5] != 0xa5a5a5a5) return 0;
    *(ULONG *)c_GetPhyAdd(0x500c) = 0x3007;
    FillMemory(c_GetPhyAdd(0x2ff8), sizeof(output), 0x6b);
    if (!cpu->copy_memory_from(base + 0xff8, (BYTE *)output, sizeof output) ||
        output[0] != 0x6b6b6b6b || output[5] != 0x6b6b6b6b) return 0;
    c_setPG(0);
    c_setPE(0);
    return 1;
}

static int debug_resume_flag(void)
{
    /* IRETD resumes at F000:1014 with RF. The first INC must run once;
     * jumping back must fault before a second INC. A stuck RF reaches DEAD. */
    unsigned char program[] = {
        0x66,0x68,0x02,0x00,0x01,0x00,
        0x66,0x68,0x00,0xf0,0x00,0x00,
        0x66,0x68,0x14,0x10,0x00,0x00,0x66,0xcf,
        0xff,0x06,0x04,0x03,0x83,0x3e,0x04,0x03,0x02,
        0x73,0x02,0xeb,0xf3,0xb8,0xad,0xde,0xd6,0xfe};
    unsigned char handler[] = {0xb8,0xef,0xbe,0xd6,0xfe};
    unsigned char vector[] = {0x00,0x12,0x00,0xf0};
    c_cpu_init();
    CopyMemory(c_GetPhyAdd(0xf1000), program, sizeof(program));
    CopyMemory(c_GetPhyAdd(0xf1200), handler, sizeof(handler));
    CopyMemory(c_GetPhyAdd(4), vector, sizeof(vector));
    ZeroMemory(c_GetPhyAdd(0x304), 2);
    MOV_DR(0, 0xf1014);
    MOV_DR(7, 1);
    c_setIP(0x1000);
    c_cpu_simulate();
    return c_getAX() == 0xbeef && *c_GetPhyAdd(0x304) == 1 &&
        (CCPU_DR[6] & 1) && !debug_exception_pending;
}

static int debug_fault_cancellation(void)
{
    /* DIV reads a watched zero divisor, then raises #DE before retirement.
     * The pending data breakpoint must be cancelled, not delivered in #DE. */
    unsigned char program[] = {0xf6,0x36,0x00,0x03,
        0x90,0xb8,0xef,0xbe,0xd6,0xfe};
    unsigned char divide_handler[] = {0xff,0x06,0x02,0x03,
        0x55,0x89,0xe5,0x83,0x46,0x02,0x04,0x5d,0xcf};
    unsigned char debug_handler[] = {0xb8,0xad,0xde,0xd6,0xfe};
    unsigned char vectors[] = {0x00,0x11,0x00,0xf0,0x00,0x12,0x00,0xf0};
    c_cpu_init();
    CopyMemory(c_GetPhyAdd(0xf1000), program, sizeof(program));
    CopyMemory(c_GetPhyAdd(0xf1100), divide_handler, sizeof(divide_handler));
    CopyMemory(c_GetPhyAdd(0xf1200), debug_handler, sizeof(debug_handler));
    CopyMemory(c_GetPhyAdd(0), vectors, sizeof(vectors));
    ZeroMemory(c_GetPhyAdd(0x300), 4);
    MOV_DR(0, 0x300);
    MOV_DR(7, 0x00030001); /* one-byte read/write */
    c_setIP(0x1000);
    c_cpu_simulate();
    return c_getAX() == 0xbeef && *c_GetPhyAdd(0x302) == 1 &&
        (CCPU_DR[6] & 1) && !debug_exception_pending;
}

static void report(const char *text)
{
    DWORD written;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), text, lstrlenA(text), &written, NULL);
}

static int stale_pic_notification(void)
{
    /* Actual PIC has no pending line; actual CCPU receives a stale wakeup.
     * No fake ISR or replacement intack body. INT FFFF must not be dispatched. */
    static const unsigned char program[] = {
        0xfb, 0x90, 0x90, 0x90, 0xb8, 0xef, 0xbe, 0xd6, 0xfe
    };
    uint32_t hook = 0;
    c_cpu_init();
    ica0_init();
    ica1_init();
    if (ica_intack(&hook) != -1) return 0;
    CopyMemory(c_GetPhyAdd(0xf1000), program, sizeof(program));
    c_cpu_interrupt(CPU_HW_INT, 0);
    c_setIP(0x1000);
    c_cpu_simulate();
    return c_getAX() == 0xbeef;
}

static DWORD WINAPI raise_reset(void *context)
{
    volatile unsigned char *entered = context;
    const char *delay_text = getenv("CCPU_HALT_DELAY_MS");
    DWORD delay = 50;
    DWORD start = GetTickCount();
    if (delay_text != NULL) {
        unsigned long parsed = strtoul(delay_text, NULL, 10);
        if (parsed >= 1 && parsed <= 5000)
            delay = (DWORD)parsed;
    }
    while (*entered != 1 || !quick_fired) {
        if (GetTickCount() - start > 5000) {
            c_cpu_interrupt(CPU_HW_RESET, 0);
            return 1;
        }
        Sleep(1);
    }
    if (irq_ready) {
        unsigned char poll = 0;
        int slave = irq_case == 4;
        ica_hw_interrupt(slave, 1, 1);
        if (irq_case == 5 || irq_case == 6)
            ica_hw_interrupt(0, 4, 1);
        if (irq_case == 7)
            ica_hw_interrupt(0, 7, 1);
        if (irq_case == 6) {
            /* AEOI can raise IRQ4 inside the acknowledgement of IRQ1. */
            ica_outb(0x20, 0x0c);
            ica_inb(0x20, &poll);
            if (poll != 0x81) ExitProcess(72);
        } else if (irq_case != 2)
            ica_clear_int(slave, 1);
        if (irq_case == 3)
            ica_hw_interrupt(0, 1, 1);
        SetEvent(irq_ready);
    }
    /* HALT must dispatch the queued callback before the reset wakes it. */
    Sleep(delay);
    halt_quick_count_before_reset = c_cpu_q_ev_get_count();
    c_cpu_interrupt(CPU_HW_RESET, 0);
    return quick_fired == 42 && !halt_quick_count_before_reset ? 0 : 2;
}

static LONG WINAPI report_exception(EXCEPTION_POINTERS *e)
{
    char message[128];
    wsprintfA(message, "exception=%08lx rva=%lx\n",
        e->ExceptionRecord->ExceptionCode,
        (unsigned long)((uintptr_t)e->ExceptionRecord->ExceptionAddress -
            (uintptr_t)GetModuleHandle(NULL)));
    report(message);
    wsprintfA(message, "caller-rva=%lx\n",
        *(DWORD *)(uintptr_t)e->ContextRecord->Esp - (DWORD)(uintptr_t)GetModuleHandle(NULL));
    report(message);
    return EXCEPTION_EXECUTE_HANDLER;
}

/* Execute an authored BOP instruction through the actual BIOS vector and
 * original CCPU. Unknown operation is side-effect-free; verify both privilege
 * rejection and protected-mode result registers before the next instruction. */
extern void (*BIOS[])(void);
extern uint32_t c_getEIP(void);
extern ULONG c_getEAX(void),c_getECX(void);
static int real_vm_bop(int protected_mode, const unsigned char *code, unsigned length, DWORD expected)
{
    unsigned char gdt[] = {
        0,0,0,0,0,0,0,0,
        0xff,0xff,0,0,0x0f,0x9b,0,0,
        0xff,0xff,0,0,0,0x93,0,0};
    unsigned char program[38] = {
        0x66,0xb8,0x10,0x32,0x54,0x76, /* unrelated EAX */
        0x66,0xb9,0x44,0x33,0x22,0x11, /* preserve ECX */
        0x66,0xba,0x11,0x22,0x33,0x44,
        0x66,0xbe,0x55,0x66,0x77,0x88,
        0x66,0xbb,0x99,0xaa,0xbb,0xcc};
    const compat_guest_memory_cpu_access *cpu = compat_guest_memory_cpu_access_current();
    c_cpu_init();
    if (!compat_vm_services_initialize(&BIOS[COMPAT_VM_DEVICE_BOP])) return 0;
    CopyMemory(program+30, code, length);
    program[30+length] = 0xd6;
    program[31+length] = 0xfe;
    CopyMemory(c_GetPhyAdd(0xf1000), program, sizeof(program));
    if (protected_mode) {
        CopyMemory(c_GetPhyAdd(0x1000), gdt, sizeof(gdt));
        c_setGDT_BASE_LIMIT(0x1000, sizeof(gdt)-1);
        c_setPE(1);
        c_setCS(8); c_setSS(0x10); c_setDS(0x10); c_setSP(0x800);
    }
    c_setIP(0x1000);
    c_cpu_simulate();
    return c_getEIP() == 0x1020u + length && c_getEAX() == expected &&
        cpu->ebx() == 0xffff && cpu->edx() == 0 && cpu->esi() == 0 &&
        c_getECX() == 0x11223344 && (cpu->flags() & 1u);
}

int main(int argc, char **argv)
{
    static const unsigned short expected[] = {0xbeef,0xbeef,0x2345,0x2345,0xbeef,0x3445,0x3445,0x3445};
    ntvdm_exe_session owner;
    HANDLE producer;
    DWORD producer_result = 1;
    unsigned short ax;
    char message[128];
    /* Padding permits either retained-IP or post-HLT-IP continuation in the
     * deliberately broken baseline to reach the DEAD sentinel safely. */
    unsigned char program[] = {0xc6,0x06,0x00,0x02,0x01,0xf4,0x90,
        0xb8,0xad,0xde,0xd6,0xfe};
    unsigned char reset_vector[] = {0xb8,0xef,0xbe,0xd6,0xfe};
    SetUnhandledExceptionFilter(report_exception);
    if (!ntvdm_exe_dpmi_initialize()) return 13;
    report("ntvdm-exe/session/gdp\n");
    ntvdm_exe_session_initialize(&owner, 412);
    if (!compat_runtime_thread_initialize() || !ntvdm_exe_session_activate(&owner) || !ntvdm_exe_session_thread_bind(&owner) ||
        setup_global_data_ptr() == NULL) return 2;
    if (!compat_worker_ccpu_wait_begin()) return 12;
    report("sas-init\n");
    sas_init(0x200000);
    if (!ntvdm_exe_session_guest_memory_begin(&owner)) return 3;
    report("vga/cpu-init\n");
    setup_vga_globals();

    debug_exception_pending = 1;
    CCPU_DR[6] = 0x4001;
    c_cpu_init();
    if (debug_exception_pending || CCPU_DR[6]) return 6;
    report("guest-program\n");
    c_sas_stores(0xf1000, program, sizeof(program));
    c_sas_stores(0xffff0, reset_vector, sizeof(reset_vector));
    /* The formal SAS initialization installs ROM protection. This test owns
     * its synthetic image: fill its backing explicitly, without asking guest
     * writes to overwrite ROM or changing the product ROM policy. */
    CopyMemory(c_GetPhyAdd(0xf1000), program, sizeof(program));
    CopyMemory(c_GetPhyAdd(0xffff0), reset_vector, sizeof(reset_vector));
    *c_GetPhyAdd(0x200) = 0;
    InitializeIcaLock();
    InitPerfCounter();
    q_event_init();
    if (argc > 1) {
        /* 0 CLI, 1 STI, 2 live, 3 reassert, 4 cascade, 5 other line, 6 AEOI poll, 7 IRQ7. */
        unsigned char halt[] = {0xc6,0x06,0x00,0x02,0x01,0xfb,0x90,0xf4,0x90,0xb8,0xad,0xde,0xd6,0xfe};
        unsigned char handler[] = {0xb8,0x45,0x23,0xd6,0xfe};
        if (argc != 2 || !argv[1][0] || argv[1][1]) return 73;
        irq_case = argv[1][0] - '0';
        if ((unsigned)irq_case >= ARRAYSIZE(expected)) return 73;
        irq_ready = CreateEvent(NULL, FALSE, FALSE, NULL);
        if (!irq_ready) return 74;
        if (irq_case == 0) halt[5] = 0xfa;
        DelayIrqLine = 0;
        ica0_init();
        ica1_init();
        ica_outb(0x20,0x11); ica_outb(0x21,8); ica_outb(0x21,4);
        ica_outb(0x21,irq_case == 6 ? 3 : 1); ica_outb(0x21,0);
        ica_outb(0xa0,0x11); ica_outb(0xa1,0x70); ica_outb(0xa1,2);
        ica_outb(0xa1,1); ica_outb(0xa1,0);
        *(uint32_t *)c_GetPhyAdd(9*4) = 0xf0001300;
        *(uint32_t *)c_GetPhyAdd(0x71*4) = 0xf0001300;
        *(uint32_t *)c_GetPhyAdd(12*4) = 0xf0001400;
        *(uint32_t *)c_GetPhyAdd(15*4) = 0xf0001400;
        CopyMemory(c_GetPhyAdd(0xf1000), halt, sizeof(halt));
        CopyMemory(c_GetPhyAdd(0xf1300), handler, sizeof(handler));
        handler[2] = 0x34;
        CopyMemory(c_GetPhyAdd(0xf1400), handler, sizeof(handler));
        c_setSS(0);
        c_setSP(0x7000);
    }
    /* Reset must win before the restored instruction writes 0200h,
     * even when the restored task has no pending debug exception. */
    else {
        extern void ccpu_restore_debug_context(const uint32_t *, int);
        const uint32_t regs[6] = {0};
        for (int pending = 0; pending <= 1; ++pending) {
            c_setIP(0x1000);
            ccpu_restore_debug_context(regs, pending);
            c_cpu_interrupt(CPU_HW_RESET, 0);
            c_cpu_simulate();
            if (*c_GetPhyAdd(0x200) || c_getAX() != 0xbeef || debug_exception_pending) return 18;
        }
    }
    add_q_event_t(halt_quick, 1000, 42);
    if (c_cpu_q_ev_get_count() <= 3) return 15;
    producer = CreateThread(NULL, 0, raise_reset, c_GetPhyAdd(0x200), 0, NULL);
    if (!producer) return 4;
    c_setIP(0x1000);
    report("simulate\n");
    c_cpu_simulate();
    ax = c_getAX();
    if (WaitForSingleObject(producer, 6000) != WAIT_OBJECT_0 ||
        !GetExitCodeThread(producer, &producer_result)) return 5;
    CloseHandle(producer);
    wsprintfA(message, "original-CCPU HALT RESET: AX=%04x producer=%lu quick=%lu\n",
        ax, producer_result, (unsigned long)halt_quick_count_before_reset);
    report(message);
    if (irq_ready) {
        CloseHandle(irq_ready);
        wsprintfA(message, "CCPU_HALT_IRQ case=%d AX=%04x expected=%04x\n", irq_case, ax, expected[irq_case]);
        report(message);
        return ax != expected[irq_case] || producer_result != 0;
    }
    /* BEEF proves execution restarted at the actual c_cpu_reset vector;
     * DEAD means it merely left HLT and continued after the instruction. */
    if (ax != 0xbeef || producer_result != 0) return 1;
    /* Only one sample may be consumed before the next CPU tick. */
    {
        extern int qevCalibCycle;
        extern void quick_tick_recalibrate(void);
        quick_tick_recalibrate();
        if (qevCalibCycle != 1) return 16;
        quick_tick_recalibrate();
        if (qevCalibCycle != 1) return 17;
    }
    if (!debug_fault_cancellation()) return 7;
    report("S38_CCPU_DIV_FAULT_CANCELS_PENDING_DEBUG_OK\n");
    if (!debug_resume_flag()) return 8;
    report("S38_CCPU_RF_SUPPRESS_ONCE_THEN_BREAK_OK\n");
    if (!debug_descriptor_preflight()) return 9;
    report("S38_CCPU_REAL_DESCRIPTOR_PAGING_REFUSAL_OK\n");
    if (!debug_task_switch(1, 0) || !debug_task_switch(0, 0) ||
        !debug_task_switch(1, 1) || !debug_task_switch(0, 1)) return 10;
    report("S38_CCPU_TSS_TBIT_SINGLE_DELIVERY_OK\n");
    if (!stale_pic_notification()) return 11;
    report("T430_CCPU_STALE_PIC_SENTINEL_OK\n");
    {
        /* Snapshot before open distinguishes a real service from invalid encoding. */
        static const unsigned char snapshot[] = {0xc4,0xc5,0xb2,2};
        static const unsigned char invalid[] = {0xc4,0xc5,0xb2,0xff};
        static const unsigned char short_bop[] = {0xd6,0xb2};
        static const unsigned char plain[] = {0xc4,0xc4,0xb2};
        static const unsigned char extra[] = {0xc4,0xc6,0xb2,0xb2,2};
        static const unsigned char longer[] = {0xc4,0xc7,0xb2,0xc5,0xb2,2};
        if (!real_vm_bop(0, snapshot, sizeof(snapshot), ERROR_ACCESS_DENIED) ||
            !real_vm_bop(1, snapshot, sizeof(snapshot), ERROR_NOT_READY) ||
            !real_vm_bop(1, invalid, sizeof(invalid), ERROR_INVALID_FUNCTION) ||
            !real_vm_bop(1, short_bop, sizeof(short_bop), ERROR_INVALID_FUNCTION) ||
            !real_vm_bop(1, plain, sizeof(plain), ERROR_INVALID_FUNCTION) ||
            !real_vm_bop(1, extra, sizeof(extra), ERROR_INVALID_FUNCTION) ||
            !real_vm_bop(1, longer, sizeof(longer), ERROR_INVALID_FUNCTION)) return 14;
    }
    report("CCPU_VM_BOP_CALLBACK_REGISTERS_OK real_denied=1 protected=1 synchronous=1\n");
    compat_worker_ccpu_wait_end();
    return 0;
}
