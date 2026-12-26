#include "machine.h"

enum { VM = 0x40000, FRAME = 0x40100, V86 = 0x50000, VM_FIELD = 0x80, VMD_ENTRY = 0x23450 };

typedef struct {
    unsigned step, fail, broadcast, instructions;
    unsigned expected, instance;
} fixture;

static void niddb(uc_engine *cpu, uint64_t address, uint32_t size, void *context)
{
    fixture *f = context;
    static const uint8_t instruction[] = {0xc4, 0xc4, 0xb1};
    uint8_t opcode[sizeof(instruction)];
    (void)size;
    ++f->instructions;
    UC(uc_mem_read(cpu, address, opcode, sizeof(opcode)));
    if (memcmp(opcode, instruction, sizeof(instruction))) return;
    CHECK(f->expected && machine_reg(cpu, UC_X86_REG_EAX) == f->expected);
    CHECK(machine_reg(cpu, UC_X86_REG_EBX) == VM);
    if (f->expected == 3 || f->expected == 9) {
        uint32_t flags = machine_reg(cpu, UC_X86_REG_EFLAGS);
        CHECK(!(flags & 1));
        if (f->instance == UINT32_MAX) machine_set(cpu, UC_X86_REG_EFLAGS, flags | 1);
        else machine_set(cpu, UC_X86_REG_EAX, f->instance);
    }
    f->expected = 0;
    machine_set(cpu, UC_X86_REG_EIP, (uint32_t)address + sizeof(instruction));
}

static void vmm(uc_engine *cpu, uint32_t vector, void *context)
{
    fixture *f = context;
    uint32_t ip = machine_reg(cpu, UC_X86_REG_EIP);
    uint32_t sp = machine_reg(cpu, UC_X86_REG_ESP), item = machine_get(cpu, sp);
    uint32_t result = 1;
    CHECK(vector == 0x20);
    unsigned fail = ++f->step == f->fail;
    switch (machine_get(cpu, ip)) {
    case 0x100a7:
        CHECK(item == 4 && !machine_get(cpu, sp + 4));
        result = VM_FIELD;
        break;
    case 0x100a8:
        CHECK(item == 4 && machine_get(cpu, sp + 4) == 4);
        result = f->fail == 6 ? 0x100000 : VMD_ENTRY;
        break;
    case 0x10041:
        CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 0x2f);
        f->broadcast = machine_reg(cpu, UC_X86_REG_ESI);
        machine_set(cpu, UC_X86_REG_EFLAGS, 2 | fail);
        break;
    case 0x100a6:
        CHECK(!machine_get(cpu, sp + 4));
        CHECK(f->step == 4 && machine_get(cpu, item + 8) == 0x4ac);
        CHECK(machine_get(cpu, item + 12) == 1);
        CHECK(machine_get(cpu, item + 16) == 0x200);
        break;
    default: CHECK(0);
    }
    machine_set(cpu, UC_X86_REG_EAX, fail ? 0 : result);
    machine_set(cpu, UC_X86_REG_EIP, ip + 4);
}

static void dispatch(uc_engine *cpu, fixture *f, unsigned entry, unsigned event, unsigned bop, unsigned error)
{
    f->expected = bop;
    machine_set(cpu, UC_X86_REG_EAX, event);
    machine_call32(cpu, entry);
    CHECK(!f->expected && (machine_reg(cpu, UC_X86_REG_EFLAGS) & 1) == error);
    CHECK(machine_reg(cpu, UC_X86_REG_EAX) == event && machine_reg(cpu, UC_X86_REG_EBX) == VM);
}

void run_insignia(machine_bytes payload)
{
    uint32_t ddb;
    uc_engine *cpu = machine_open(UC_MODE_32, 0x100000);
    fixture f = {0};
    uc_hook code, init;
    memcpy(&ddb, machine_slice(payload, payload.size - sizeof(ddb), sizeof(ddb)), sizeof(ddb));
    CHECK(payload.size < VM);
    CHECK(ddb < payload.size && ddb + 0x38 <= payload.size);
    UC(uc_mem_write(cpu, 0, payload.data, payload.size));
    machine_put(cpu, VM + 4, V86);
    machine_set(cpu, UC_X86_REG_EBP, FRAME);
    machine_set(cpu, UC_X86_REG_EBX, VM);
    UC(uc_hook_add(cpu, &code, UC_HOOK_CODE, (void *)(uintptr_t)niddb, &f, 0, payload.size - 1));
    UC(uc_hook_add(cpu, &init, UC_HOOK_INTR, (void *)(uintptr_t)vmm, &f, 1, 0));
    CHECK(!machine_get(cpu, ddb + 0x2c));
    unsigned control = machine_get(cpu, ddb + 0x18);
    CHECK(control < payload.size);
    for (f.fail = 1; f.fail <= 5; ++f.fail) {
        f.step = 0;
        dispatch(cpu, &f, control, 0, 0, f.fail <= 3);
        if (f.fail > 3) dispatch(cpu, &f, control, 1, 0, f.fail == 4);
        CHECK(f.step == (f.fail <= 4 ? f.fail : 4));
    }
    CHECK(f.broadcast < payload.size && machine_get(cpu, VMD_ENTRY) == 0xcbbfc4c4u);

    machine_put_word(cpu, FRAME + 28, 0x1607);
    uint8_t unrelated[64] = {0};
    unrelated[28] = 7; unrelated[29] = 0x16;
    machine_call32(cpu, f.broadcast);
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1);
    machine_equal(cpu, FRAME, unrelated, sizeof(unrelated));
    unrelated[16] = 12;
    unrelated[24] = 2;
    UC(uc_mem_write(cpu, FRAME, unrelated, sizeof(unrelated)));
    machine_call32(cpu, f.broadcast);
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1);
    machine_equal(cpu, FRAME, unrelated, sizeof(unrelated));
    machine_put_word(cpu, FRAME + 24, 0);
    machine_call32(cpu, f.broadcast);
    CHECK(!(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    CHECK(machine_word(cpu, FRAME + 24) == 1);
    machine_put_word(cpu, FRAME + 4, 0xffff);
    machine_call32(cpu, f.broadcast);
    CHECK(!(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    CHECK(machine_word(cpu, FRAME + 60) == VMD_ENTRY / 16 && !machine_word(cpu, FRAME + 28));
    CHECK(!machine_word(cpu, FRAME + 4));

    machine_put(cpu, V86 + 0x4ac, 0xabcdef01);
    dispatch(cpu, &f, control, 3, 3, 0);
    CHECK(machine_get(cpu, VM + VM_FIELD) == 1 && machine_get(cpu, V86 + 0x4ac) == 0xabcdef00);
    f.instance = 79;
    dispatch(cpu, &f, control, 7, 9, 0);
    CHECK(machine_get(cpu, VM + VM_FIELD) == 1 && machine_get(cpu, V86 + 0x4ac) == 0xabcdef4f);
    dispatch(cpu, &f, control, 9, 0, 0);
    dispatch(cpu, &f, control, 11, 11, 0);
    dispatch(cpu, &f, control, 11, 0, 0);
    CHECK(!machine_get(cpu, VM + VM_FIELD));
    for (unsigned i = 0; i < 2; ++i) {
        machine_put(cpu, VM + VM_FIELD, 1); /* inherited system VM registration */
        f.instance = i ? UINT32_MAX : 80;
        dispatch(cpu, &f, control, 7, 9, 1);
        CHECK(!machine_get(cpu, VM + VM_FIELD) && machine_get(cpu, V86 + 0x4ac) == 0xabcdef4f);
        dispatch(cpu, &f, control, 11, 0, 0);
    }
    f.step = f.fail = 0;
    dispatch(cpu, &f, control, 5, 0x17, 0);
    dispatch(cpu, &f, control, 0x17, 0x17, 0);
    dispatch(cpu, &f, control, 0x18, 0, 0);
    CHECK(!f.step && machine_reg(cpu, UC_X86_REG_EBP) == FRAME);
    f.fail = 6;
    dispatch(cpu, &f, control, 0, 0, 1);
    CHECK(f.step == 2);
    fprintf(stderr, "INSIGNIA instructions=%u\n", f.instructions);
    UC(uc_close(cpu));
    puts("PASS INSIGNIA mouse query and VM registration lifetime");
}
