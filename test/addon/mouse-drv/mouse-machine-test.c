#include "machine.h"
#include <wchar.h>

typedef struct {
    int status;
    char message[256];
} mouse_run;

static void mouse_dos(uc_engine *cpu, uint32_t vector, void *context)
{
    mouse_run *run = context;
    uint16_t ax = (uint16_t)machine_reg(cpu, UC_X86_REG_AX);
    unsigned service = ax >> 8;
    uint32_t slot = (ax & 255) * 4;
    if (vector == 0x21) {
        switch (service) {
        case 0x25:
            machine_put_word(cpu, slot, (uint16_t)machine_reg(cpu, UC_X86_REG_DX));
            machine_put_word(cpu, slot + 2, (uint16_t)machine_reg(cpu, UC_X86_REG_DS));
            return;
        case 0x35:
            machine_set(cpu, UC_X86_REG_BX, machine_word(cpu, slot));
            machine_set(cpu, UC_X86_REG_ES, machine_word(cpu, slot + 2));
            return;
        case 9: {
            uint32_t text = (machine_reg(cpu, UC_X86_REG_DS) << 4) + machine_reg(cpu, UC_X86_REG_DX);
            unsigned i;
            for (i = 0; i + 1 < sizeof(run->message); ++i) {
                char byte;
                UC(uc_mem_read(cpu, text + i, &byte, 1));
                if (byte == '$') break;
                run->message[i] = byte;
            }
            CHECK(i + 1 < sizeof(run->message));
            run->message[i] = 0;
            return;
        }
        case 0x4c:
            run->status = ax & 255;
            UC(uc_emu_stop(cpu));
            return;
        default:
            CHECK(0);
        }
    } else {
        uint32_t flags = machine_reg(cpu, UC_X86_REG_EFLAGS);
        uint16_t sp = (uint16_t)(machine_reg(cpu, UC_X86_REG_SP) - 6);
        uint32_t stack = (machine_reg(cpu, UC_X86_REG_SS) << 4) + sp;
        uint16_t ip = machine_word(cpu, vector * 4), cs = machine_word(cpu, vector * 4 + 2);
        CHECK(vector == 0x2f || vector == 0x31 || vector == 0x33);
        machine_put_word(cpu, stack, (uint16_t)machine_reg(cpu, UC_X86_REG_IP));
        machine_put_word(cpu, stack + 2, (uint16_t)machine_reg(cpu, UC_X86_REG_CS));
        machine_put_word(cpu, stack + 4, (uint16_t)flags);
        machine_set(cpu, UC_X86_REG_SP, sp);
        machine_set(cpu, UC_X86_REG_EFLAGS, flags & ~0x300u);
        machine_set(cpu, UC_X86_REG_CS, cs);
        machine_set(cpu, UC_X86_REG_IP, ip);
    }
}

void run_mouse(machine_bytes payload)
{
    static const uint8_t iret = 0xcf;
    mouse_run run = {-1, {0}};
    uc_engine *cpu = machine_open(UC_MODE_16, 0x100000);
    uc_hook hook;
    CHECK(payload.size < 0xfd00);
    UC(uc_mem_write(cpu, 0x10100, payload.data, payload.size));
    UC(uc_mem_write(cpu, 0x1fe00, &iret, sizeof(iret)));
    for (uint32_t vector = 0; vector < 256; ++vector) {
        machine_put_word(cpu, vector * 4, 0xfe00);
        machine_put_word(cpu, vector * 4 + 2, 0x1000);
    }
    machine_set(cpu, UC_X86_REG_CS, 0x1000);
    machine_set(cpu, UC_X86_REG_DS, 0x1000);
    machine_set(cpu, UC_X86_REG_ES, 0x1000);
    machine_set(cpu, UC_X86_REG_SS, 0x1000);
    machine_set(cpu, UC_X86_REG_SP, 0xfffe);
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)mouse_dos, &run, 1, 0));
    UC(uc_emu_start(cpu, 0x10100, 0x20000, 2000000, 1000000));
    printf("fixture exit=%d %s", run.status, run.message);
    CHECK(run.status == 0 && strstr(run.message, "PASS"));
    UC(uc_close(cpu));
}
