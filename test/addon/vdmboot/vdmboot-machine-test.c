#include "machine.h"

enum { BASE = 0x20000, ROOT = 0x1800, CHILD = 0x1900 };
typedef struct { unsigned dedicated, parent, shell, reached; } admission;
static void interrupt(uc_engine *cpu, uint32_t vector, void *opaque)
{
    admission *a = opaque;
    unsigned ax = machine_reg(cpu, UC_X86_REG_AX);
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
void run_vdmboot(machine_bytes payload)
{
    admission cases[] = {{0, ROOT, 1, 0}, {1, ROOT, 0, 0}, {1, CHILD, 1, 0}, {1, ROOT, 1, 0}};
    size_t bop = 0;
    while (bop + 4 <= payload.size && memcmp(payload.data + bop, "\xc4\xc4\x54\x10", 4)) ++bop;
    CHECK(bop + 4 <= payload.size && payload.size < 0xff00);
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
        UC(uc_emu_start(cpu, BASE + 0x100, BASE + 0x100 + bop, 1000000, 10000));
        CHECK(machine_reg(cpu, UC_X86_REG_IP) == 0x100 + bop);
        machine_set(cpu, UC_X86_REG_AL, cases[i].dedicated);
        UC(uc_emu_start(cpu, BASE + 0x104 + bop, BASE + 0x10000, 1000000, 10000));
        CHECK(cases[i].reached);
        UC(uc_close(cpu));
    }
    puts("PASS VDMBOOT dedicated worker and root COMMAND before UMB");
}
