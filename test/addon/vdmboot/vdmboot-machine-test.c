#include "machine.h"

enum { BASE = 0x20000, ROOT = 0x1800, CHILD = 0x1900 };
typedef struct { unsigned dedicated, parent, shell, reached; } admission;
static void interrupt(uc_engine *cpu, uint32_t vector, void *opaque)
{
    admission *a = opaque;
    unsigned ax = machine_reg(cpu, UC_X86_REG_AX);
    if (vector == 0x40) {
        /* BIOS4 reports no drives, or two drives with nine sectors per track. */
        unsigned drive = machine_reg(cpu, UC_X86_REG_DL);
        if (ax == 0x0800) {
            CHECK(drive <= 1);
            machine_set(cpu, UC_X86_REG_DL, drive ? 2 : 0);
            machine_set(cpu, UC_X86_REG_CX, drive ? 0x4f09 : 0);
            machine_set(cpu, UC_X86_REG_AX, 0);
            machine_set(cpu, UC_X86_REG_EFLAGS, 2);
        } else {
            CHECK(drive == 1 && ax == 0x0201);
            machine_set(cpu, UC_X86_REG_AX, 0x8000);
            machine_set(cpu, UC_X86_REG_EFLAGS, 3);
        }
        return;
    }
    if (vector == 0x2f) {
        CHECK(ax == 0x5501 && a->dedicated);
        machine_set(cpu, UC_X86_REG_DS, ROOT);
        if (a->shell) machine_set(cpu, UC_X86_REG_AX, 0);
        return;
    }
    CHECK(vector == 0x21);
    CHECK(ax == (a->dedicated && a->shell && a->parent == ROOT ? 0x5803u : 0x4c20u));
    a->reached = 1;
    UC(uc_emu_stop(cpu));
}
static unsigned find_bop(machine_bytes payload, const char *code, unsigned size)
{
    for (unsigned i = 0; i + size <= payload.size; ++i)
        if (!memcmp(payload.data + i, code, size)) return 0x100 + i;
    CHECK(0);
    return 0;
}

static void observe_eoi(uc_engine *cpu, uint32_t port, int size, uint32_t value, void *opaque)
{
    unsigned *ports = opaque;
    (void)cpu;
    CHECK(size == 1 && value == 0x20);
    *ports = (*ports << 8) | port;
}

static void invoke_vector(uc_engine *cpu, unsigned vector, unsigned ax, unsigned flags)
{
    unsigned segment = machine_word(cpu, vector * 4 + 2);
    unsigned offset = machine_word(cpu, vector * 4);
    machine_set(cpu, UC_X86_REG_AX, ax);
    machine_set(cpu, UC_X86_REG_CS, segment);
    machine_set(cpu, UC_X86_REG_EFLAGS, 2);
    machine_set(cpu, UC_X86_REG_SP, 0xfff8);
    machine_put_word(cpu, BASE + 0xfff8, 0x80);
    machine_put_word(cpu, BASE + 0xfffa, BASE >> 4);
    machine_put_word(cpu, BASE + 0xfffc, (uint16_t)flags);
    machine_execute(cpu, segment * 16 + offset, BASE + 0x80, 1, 128);
    CHECK(machine_reg(cpu, UC_X86_REG_CS) == BASE >> 4 && machine_reg(cpu, UC_X86_REG_IP) == 0x80);
    CHECK(machine_reg(cpu, UC_X86_REG_SP) == 0xfffe);
}

static void deliver_irq(uc_engine *cpu, unsigned vector, unsigned expected_ports)
{
    unsigned ports = 0;
    uc_hook hook;
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INSN, (void *)(uintptr_t)observe_eoi,
                   &ports, 1, 0, UC_X86_INS_OUT));
    invoke_vector(cpu, vector, 0x4321, 0x203);
    UC(uc_hook_del(cpu, hook));
    CHECK(ports == expected_ports);
    CHECK(machine_reg(cpu, UC_X86_REG_AX) == 0x4321);
    CHECK((machine_reg(cpu, UC_X86_REG_EFLAGS) & 0x201) == 0x201);
}

static void floppy(uc_engine *cpu)
{
    CHECK(machine_get(cpu, 0x0e * 4) == 0xf000ef57);
    CHECK(machine_get(cpu, 0x40 * 4) == 0xf000ec49);
    machine_set(cpu, UC_X86_REG_DL, 0);
    invoke_vector(cpu, 0x13, 0x0800, 0x203);
    CHECK(machine_reg(cpu, UC_X86_REG_DL) == 0 && machine_reg(cpu, UC_X86_REG_CL) == 18);
    CHECK(machine_reg(cpu, UC_X86_REG_AX) == 0 && !(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    machine_set(cpu, UC_X86_REG_DL, 1);
    invoke_vector(cpu, 0x13, 0x0800, 0x203);
    CHECK(machine_reg(cpu, UC_X86_REG_DL) == 2 && machine_reg(cpu, UC_X86_REG_CX) == 0x4f09);
    CHECK(machine_reg(cpu, UC_X86_REG_AX) == 0 && !(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    machine_set(cpu, UC_X86_REG_DL, 1);
    invoke_vector(cpu, 0x13, 0x0201, 0x202);
    CHECK(machine_reg(cpu, UC_X86_REG_AX) == 0x8000 && (machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
}

typedef struct { unsigned index, shutdown; } cmos;

static void write_cmos(uc_engine *cpu, uint32_t port, int size, uint32_t value, void *opaque)
{
    cmos *rtc = opaque;
    (void)cpu;
    (void)size;
    if (port == 0x70) rtc->index = value & 0x7f;
    if (port == 0x71 && rtc->index == 0x0f) rtc->shutdown = value;
}

static void warm_reset(uc_engine *cpu, machine_bytes payload)
{
    unsigned dispatch = find_bop(payload, "\xc4\xc4\x58\x02", 4);
    unsigned next = find_bop(payload, "\xc4\xc4\x54\x01", 4);
    unsigned release = next;
    while (release > dispatch && machine_get(cpu, BASE + release) != 0x0158c4c4) --release;
    CHECK(release > dispatch);
    CHECK(machine_word(cpu, 0x469) == BASE >> 4);
    unsigned entry = BASE + machine_word(cpu, 0x467);
    /* Model BIOS shutdown code 0Ah. Only a successful warm sync can return 35. */
    static const struct { uint16_t flag, error, result; } cases[] = {
        {0, 0, 34}, {0x1234, 0, 35}, {0x1234, 1, 34}
    };
    for (unsigned i = 0; i < sizeof cases / sizeof *cases; ++i) {
        machine_put_word(cpu, 0x472, cases[i].flag);
        unsigned start = entry;
        if (cases[i].flag) {
            machine_execute(cpu, start, BASE + dispatch, 1, 64);
            CHECK(machine_reg(cpu, UC_X86_REG_IP) == dispatch);
            unsigned request = (machine_reg(cpu, UC_X86_REG_DS) << 4) + machine_reg(cpu, UC_X86_REG_SI);
            CHECK(machine_word(cpu, request) == 2);
            machine_put_word(cpu, request + 14, cases[i].error);
            start = BASE + dispatch + 4;
        }
        machine_execute(cpu, start, BASE + release, 1, 64);
        CHECK(machine_reg(cpu, UC_X86_REG_IP) == release);
        machine_execute(cpu, BASE + release + 4, BASE + next, 1, 64);
        CHECK(machine_reg(cpu, UC_X86_REG_IP) == next);
        CHECK(machine_word(cpu, BASE + machine_reg(cpu, UC_X86_REG_DX) + 14) == cases[i].result);
    }
}

static void takeover(uc_engine *cpu, machine_bytes payload)
{
    /* Model the BIOS disk ISR's cascaded EOIs and AX clobber. */
    const uint8_t disk_isr[] = {0xb0, 0x20, 0xe6, 0xa0, 0xe6, 0x20, 0xb8, 0, 0x91, 0xcf};
    unsigned begin = find_bop(payload, "\xc4\xc4\x50\x1b", 4) + 4;
    unsigned end = find_bop(payload, "\xc4\xc4\x5f", 3);
    cmos rtc = {0};
    uc_hook hook;
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INSN, (void *)(uintptr_t)write_cmos,
                   &rtc, 1, 0, UC_X86_INS_OUT));
    UC(uc_mem_write(cpu, 0xf33b7, disk_isr, sizeof disk_isr));
    machine_execute(cpu, BASE + begin, BASE + end, 1, 10000);
    UC(uc_hook_del(cpu, hook));
    CHECK(machine_reg(cpu, UC_X86_REG_IP) == end);
    deliver_irq(cpu, 0x76, 0xa020);
    deliver_irq(cpu, 0x0d, 0x20);
    floppy(cpu);
    CHECK(rtc.shutdown == 0x0a);
    warm_reset(cpu, payload);
}

void run_vdmboot(machine_bytes payload)
{
    admission cases[] = {{0, ROOT, 1, 0}, {1, ROOT, 0, 0}, {1, CHILD, 1, 0}, {1, ROOT, 1, 0}};
    CHECK(payload.size < 0xff00);
    unsigned bop = find_bop(payload, "\xc4\xc4\x54\x10", 4);
    for (unsigned i = 0; i < sizeof cases / sizeof *cases; ++i) {
        uc_engine *cpu = machine_open(UC_MODE_16, 0x100000);
        uc_hook hook;
        machine_set(cpu, UC_X86_REG_CS, BASE >> 4);
        machine_set(cpu, UC_X86_REG_DS, BASE >> 4);
        machine_set(cpu, UC_X86_REG_ES, BASE >> 4);
        machine_set(cpu, UC_X86_REG_SS, BASE >> 4);
        machine_set(cpu, UC_X86_REG_SP, 0xfffe);
        UC(uc_mem_write(cpu, BASE + 0x100, payload.data, payload.size));
        UC(uc_mem_write(cpu, BASE + 0x80, "\x05 C:\\X", 6));
        machine_put_word(cpu, BASE + 0x16, (uint16_t)cases[i].parent);
        UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)interrupt, &cases[i], 1, 0));
        /* CMDSVC GETSTARTINFO belongs to NTVDM, not the x86 interpreter. */
        machine_execute(cpu, BASE + 0x100, BASE + bop, 1, 10000);
        CHECK(machine_reg(cpu, UC_X86_REG_IP) == bop);
        machine_set(cpu, UC_X86_REG_AL, cases[i].dedicated);
        machine_execute(cpu, BASE + bop + 4, BASE + 0x10000, 1, 10000);
        CHECK(cases[i].reached);
        if (cases[i].dedicated && cases[i].shell && cases[i].parent == ROOT)
            takeover(cpu, payload);
        UC(uc_close(cpu));
    }
    puts("PASS VDMBOOT worker admission, IRQ14 and IRQ5 completion, warm reset synchronization");
}
