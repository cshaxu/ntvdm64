#include "machine.h"

enum { CONTROL, BROADCAST, VM_OFFSET, MOUSE_SEGMENT, REAL_INIT, DDB, SYMBOLS };
enum { VM = 0x40000, FRAME = 0x40100, V86 = 0x50000, VM_FIELD = 0x80 };

typedef struct {
    unsigned allocation, retirement, instance;
} niddb_services;

static void niddb(uc_engine *cpu, uint64_t address, uint32_t size, void *context)
{
    niddb_services *services = context;
    static const uint8_t instruction[] = {0xc4, 0xc4, 0xb1};
    uint8_t opcode[sizeof(instruction)];
    (void)size;
    if (address < 6) return;
    UC(uc_mem_read(cpu, address, opcode, sizeof(opcode)));
    if (memcmp(opcode, instruction, sizeof(instruction))) return;
    switch (machine_reg(cpu, UC_X86_REG_EAX)) {
    case 9: ++services->allocation; break;
    case 11: ++services->retirement; break;
    default: CHECK(0);
    }
    machine_set(cpu, UC_X86_REG_EAX, services->instance);
    machine_set(cpu, UC_X86_REG_EIP, (uint32_t)address + sizeof(instruction));
}

static void list_of_lists(uc_engine *cpu, uint32_t vector, void *context)
{
    (void)context;
    CHECK(vector == 0x21 && machine_reg(cpu, UC_X86_REG_AH) == 0x52);
    machine_set(cpu, UC_X86_REG_ES, 0x1000);
    machine_set(cpu, UC_X86_REG_BX, 0x123);
}

static uint32_t reference_data(machine_bytes payload, uint32_t entry)
{
    uc_engine *cpu = machine_open(UC_MODE_16, 0x100000);
    uc_hook intr;
    UC(uc_hook_add(cpu, &intr, UC_HOOK_INTR, (void *)(uintptr_t)list_of_lists, NULL, 1, 0));
    UC(uc_mem_write(cpu, 0, payload.data, payload.size));
    machine_set(cpu, UC_X86_REG_SP, 0x8000);
    machine_put_word(cpu, 0x8000, 0x7000);
    machine_put_word(cpu, 0x10123 + 0x6a, 0x450);
    machine_put(cpu, 0x10450 + 8, 0x23000456);
    UC(uc_emu_start(cpu, entry, 0x7000, 0, 100));
    CHECK(machine_reg(cpu, UC_X86_REG_IP) == 0x7000 && !machine_reg(cpu, UC_X86_REG_AX));
    CHECK(!machine_reg(cpu, UC_X86_REG_BX) && !machine_reg(cpu, UC_X86_REG_SI));
    uint32_t address = machine_reg(cpu, UC_X86_REG_EDX);
    UC(uc_close(cpu));
    return address;
}

static void device_init(uc_engine *cpu, uint32_t vector, void *context)
{
    unsigned *step = context;
    uint32_t ip = machine_reg(cpu, UC_X86_REG_EIP);
    CHECK(vector == 0x20 && machine_get(cpu, ip) == 0x100a6);
    uint32_t item = machine_get(cpu, machine_reg(cpu, UC_X86_REG_ESP));
    CHECK(machine_get(cpu, item + 8) == (*step ? 0x23456u : 0x4acu));
    CHECK(machine_get(cpu, item + 12) == (*step ? 71u : 1u));
    CHECK(machine_get(cpu, item + 16) == 0x200);
    ++*step;
    machine_set(cpu, UC_X86_REG_EAX, 1);
    machine_set(cpu, UC_X86_REG_EIP, ip + 4);
}

void run_insignia(machine_bytes payload)
{
    uint32_t offsets[SYMBOLS];
    uc_engine *cpu = machine_open(UC_MODE_32, 0x100000);
    niddb_services services = {0, 0, 7};
    uc_hook code;
    memcpy(offsets, machine_slice(payload, payload.size - sizeof(offsets), sizeof(offsets)), sizeof(offsets));
    CHECK(payload.size < VM);
    for (unsigned i = 0; i < SYMBOLS; ++i) CHECK(offsets[i] + 4 <= payload.size);
    UC(uc_mem_write(cpu, 0, payload.data, payload.size));
    machine_put(cpu, offsets[VM_OFFSET], VM_FIELD);
    machine_put_word(cpu, offsets[MOUSE_SEGMENT], 0x2345);
    machine_put(cpu, VM + 4, V86);
    machine_set(cpu, UC_X86_REG_EBP, FRAME);
    machine_set(cpu, UC_X86_REG_EBX, VM);
    UC(uc_hook_add(cpu, &code, UC_HOOK_CODE, (void *)(uintptr_t)niddb, &services, 1, payload.size - 1));

    machine_put_word(cpu, FRAME + 28, 0x1607);
    uint8_t unrelated[64] = {0};
    unrelated[28] = 7; unrelated[29] = 0x16;
    machine_call32(cpu, offsets[BROADCAST]);
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1);
    machine_equal(cpu, FRAME, unrelated, sizeof(unrelated));
    machine_put_word(cpu, FRAME + 16, 0x000c);
    machine_call32(cpu, offsets[BROADCAST]);
    CHECK(!(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    CHECK(machine_word(cpu, FRAME + 24) == 1);
    machine_call32(cpu, offsets[BROADCAST]);
    CHECK(!(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    CHECK(machine_word(cpu, FRAME + 60) == 0x2345 && !machine_word(cpu, FRAME + 28));

    machine_set(cpu, UC_X86_REG_EAX, 7);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(!(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    CHECK(machine_get(cpu, VM + VM_FIELD) == 1 && (machine_word(cpu, V86 + 0x4ac) & 255) == 7);
    machine_set(cpu, UC_X86_REG_EAX, 11);
    machine_call32(cpu, offsets[CONTROL]);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(!machine_get(cpu, VM + VM_FIELD) && services.retirement == 1);
    services.instance = 80;
    machine_set(cpu, UC_X86_REG_EAX, 7);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1);
    CHECK(!machine_get(cpu, VM + VM_FIELD) && (machine_word(cpu, V86 + 0x4ac) & 255) == 7);
    CHECK(services.allocation == 2 && services.retirement == 1);
    unsigned step = 0;
    uc_hook init;
    UC(uc_hook_add(cpu, &init, UC_HOOK_INTR, (void *)(uintptr_t)device_init, &step, 1, 0));
    machine_put(cpu, offsets[DDB] + 0x2c, reference_data(payload, offsets[REAL_INIT]));
    machine_set(cpu, UC_X86_REG_EAX, 1);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(step == 2 && !(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    UC(uc_close(cpu));
    puts("PASS INSIGNIA mouse query and VM registration lifetime");
}
