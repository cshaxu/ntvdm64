#include "machine.h"

enum { CALLER = 0x40000, FRAME = 0x60000, STACK = 0x80000, STOP = 0x90000, CHAIN = 0x90010 };
enum { CONTROL, ENTRY, VIEW, PENDING, OWNER, PREVIOUS, SYMBOLS };
enum { VM = 0x70000, OTHER_VM = 0x71000 };

typedef struct {
    uint32_t symbols[SYMBOLS];
    uint32_t landing;
} rmm_fixture;

static void interrupt(uc_engine *cpu, uint32_t number, void *context)
{
    rmm_fixture *fixture = context;
    uint32_t ip, service;
    CHECK(number == 0x20);
    ip = machine_reg(cpu, UC_X86_REG_EIP);
    service = machine_get(cpu, ip);
    if (service == 0x100a8) {
        const uint32_t sp = machine_reg(cpu, UC_X86_REG_ESP);
        CHECK(machine_get(cpu, sp) == 2560 && machine_get(cpu, sp + 4) == 4);
        machine_set(cpu, UC_X86_REG_EAX, 0x50000);
    } else {
        CHECK(service == 0x10090);
        CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 0x10084);
        CHECK(machine_reg(cpu, UC_X86_REG_ESI) == fixture->symbols[ENTRY]);
        machine_set(cpu, UC_X86_REG_ESI, CHAIN);
    }
    machine_set(cpu, UC_X86_REG_EFLAGS, 2);
    machine_set(cpu, UC_X86_REG_EIP, ip + 4);
}

static void visit(uc_engine *cpu, uint64_t address, uint32_t size, void *context)
{
    rmm_fixture *fixture = context;
    (void)size;
    if (address == STOP || address == CHAIN || address == CALLER || address == CALLER + 37 ||
        address == CALLER + 1 || address == 0x40ff0) {
        CHECK(!fixture->landing);
        fixture->landing = (uint32_t)address;
        UC(uc_emu_stop(cpu));
    }
}

static uint32_t invoke(uc_engine *cpu, rmm_fixture *fixture, uint32_t entry, uint32_t ret,
    uint32_t ax, uint32_t client_ax, uint32_t vm)
{
    static const uint8_t empty[80] = {0};
    fixture->landing = 0;
    UC(uc_mem_write(cpu, FRAME, empty, sizeof(empty)));
    machine_put(cpu, FRAME + 28, client_ax);
    machine_put(cpu, STACK, ret);
    machine_set(cpu, UC_X86_REG_EAX, ax);
    machine_set(cpu, UC_X86_REG_EBX, vm);
    machine_set(cpu, UC_X86_REG_EBP, FRAME);
    machine_set(cpu, UC_X86_REG_ESP, STACK);
    machine_set(cpu, UC_X86_REG_ECX, 0x12345678);
    const uint32_t dx = machine_get(cpu, VM + 8) ? FRAME + 128 : 0x87654321;
    machine_set(cpu, UC_X86_REG_EDX, dx);
    UC(uc_emu_start(cpu, fixture->symbols[entry], 0x1fffff, 1000000, 10000));
    CHECK(fixture->landing);
    CHECK(machine_reg(cpu, UC_X86_REG_ECX) == 0x12345678);
    CHECK(machine_reg(cpu, UC_X86_REG_EDX) == dx);
    return fixture->landing;
}

enum { DOS_LIST = 0x1026, IFS = 0x3000, CDS = 0x4000, VIEW_BASE = 0x50000,
       DOS7_LIST = VIEW_BASE + 0x9b0 };

static void prepare_directory(uc_engine *cpu)
{
    machine_put_word(cpu, 0x703, 0x100);
    machine_put(cpu, DOS_LIST + 0x16, 0x04000000);
    machine_put_word(cpu, DOS_LIST + 0x21, 26);
    machine_put(cpu, DOS_LIST + 0x22, 0x03000000);
    machine_put(cpu, IFS, 0xffffffff);
    UC(uc_mem_write(cpu, IFS + 10, "IFS$HLP$", 8));
    machine_put(cpu, IFS + 0x30, 0x01000026);
    machine_put_word(cpu, CDS, 0x3a41);
    machine_put_word(cpu, CDS + 71, 0x3a42);
    machine_put_word(cpu, CDS + 22 * 71 + 1, 0x5c3a);
    machine_put(cpu, CDS + 26 * 71, 0xa5c0ffee);
}

static void check_directory(uc_engine *cpu, rmm_fixture *f)
{
    CHECK(machine_get(cpu, IFS + 0x30) == 0x500009b0);
    CHECK(machine_get(cpu, DOS7_LIST + 0x16) == 0x500000c0);
    CHECK(machine_get(cpu, DOS_LIST + 0x16) == 0x04000000);
    CHECK(machine_get(cpu, VIEW_BASE + 0xc0 + 17 * 88 + 67) == 0);
    machine_put(cpu, CALLER, 0x385eb70f);
    machine_put(cpu, CALLER + 7, 0x104eb70f);
    machine_put(cpu, CALLER + 34, 0x1643b70f);
    machine_put(cpu, CALLER + 38, 0x1853b70f);
    machine_put(cpu, CALLER + 52, 0x47ba);
    CHECK(invoke(cpu, f, ENTRY, CALLER, 0x21, 0x5200, VM) == CHAIN);
    machine_put(cpu, CALLER + 52, 0x58ba);
    CHECK(invoke(cpu, f, ENTRY, CALLER, 0x21, 0x5200, VM) == CALLER);
    CHECK(machine_get(cpu, FRAME + 16) == 0x9b0);
    CHECK(machine_get(cpu, FRAME + 56) == 0x5000);
    machine_put(cpu, CALLER, 0x387ab70f);
    machine_put(cpu, CALLER + 7, 0x1072b70f);
    machine_put(cpu, CALLER + 37, 0x0f164e8b);
    machine_put(cpu, CALLER + 40, 0x14c8a40f);
    machine_put(cpu, VM + 8, FRAME + 128);
    machine_put(cpu, FRAME + 128 + 28, 0x5200);
    CHECK(invoke(cpu, f, ENTRY, CALLER, 0x21, 0, VM) == CALLER);
    CHECK(machine_get(cpu, FRAME + 128 + 16) == 0x9b0);
    CHECK(machine_get(cpu, FRAME + 16) == 0);
    machine_put(cpu, VM + 8, 0);
    CHECK(machine_get(cpu, CDS + 26 * 71) == 0xa5c0ffee);
    CHECK(invoke(cpu, f, CONTROL, STOP, 3, 0, VM) == STOP);
    CHECK(machine_get(cpu, IFS + 0x30) == 0x01000026);
    CHECK(invoke(cpu, f, ENTRY, CALLER, 0x21, 0x5200, VM) == CHAIN);
}

static void run_rmm_signature(machine_bytes payload, const uint8_t *signature, size_t signature_length)
{
    static const uint8_t empty_view[26 * 88] = {0};
    static const uint8_t segment[] = {0, 0x50};
    rmm_fixture fixture = {0};
    uc_engine *cpu = machine_open(UC_MODE_32, 0x200000);
    uc_hook intr, code;
    CHECK(payload.size >= sizeof(fixture.symbols) && payload.size < CALLER);
    memcpy(fixture.symbols, payload.data + payload.size - sizeof(fixture.symbols), sizeof(fixture.symbols));
    UC(uc_mem_write(cpu, 0, payload.data, payload.size));
    UC(uc_mem_write(cpu, CALLER, signature, signature_length));
    UC(uc_hook_add(cpu, &intr, UC_HOOK_INTR, (void *)(uintptr_t)interrupt, &fixture, 1, 0));
    UC(uc_hook_add(cpu, &code, UC_HOOK_CODE, (void *)(uintptr_t)visit, &fixture, 1, 0));
    CHECK(invoke(cpu, &fixture, CONTROL, STOP, 0, 0, VM) == STOP);
    CHECK(machine_get(cpu, fixture.symbols[VIEW]) == 0x50000);
    CHECK(machine_get(cpu, fixture.symbols[PREVIOUS]) == CHAIN);
    machine_equal(cpu, 0x500c0, empty_view, sizeof(empty_view));
    CHECK(machine_get(cpu, 0x50026) == 0x50000080 && machine_get(cpu, 0x50056) == 0x500000c0);

    CHECK(invoke(cpu, &fixture, ENTRY, CALLER + 37, 0x21, 0x5200, VM) == CHAIN);
    CHECK(invoke(cpu, &fixture, ENTRY, CALLER, 0x2f, 0x0802, VM) == CHAIN);
    CHECK(invoke(cpu, &fixture, ENTRY, CALLER + 1, 0x2f, 0x0803, VM) == CHAIN);
    CHECK(invoke(cpu, &fixture, ENTRY, 0x40ff0, 0x2f, 0x0803, VM) == CHAIN);
    CHECK(invoke(cpu, &fixture, ENTRY, CALLER, 0x2f, 0x0803, VM) == CALLER);
    CHECK(machine_get(cpu, 0x50008) == 1 && machine_get(cpu, fixture.symbols[PENDING]) == CALLER + 37);
    machine_equal(cpu, FRAME + 60, segment, sizeof(segment));
    CHECK(machine_get(cpu, FRAME) == 0x20 && machine_get(cpu, FRAME + 28) == 0);

    CHECK(invoke(cpu, &fixture, ENTRY, CALLER + 37, 0x21, 0x5200, OTHER_VM) == CHAIN);
    CHECK(invoke(cpu, &fixture, ENTRY, CALLER + 1, 0x21, 0x5200, VM) == CHAIN);
    CHECK(invoke(cpu, &fixture, ENTRY, CALLER + 37, 0x21, 0x5200, VM) == CALLER + 37);
    machine_equal(cpu, FRAME + 56, segment, sizeof(segment));
    CHECK(machine_get(cpu, FRAME + 16) == 0x40);
    CHECK(machine_get(cpu, 0x5000c) == 1 && machine_get(cpu, fixture.symbols[PENDING]) == 0);
    CHECK(invoke(cpu, &fixture, ENTRY, CALLER + 37, 0x21, 0x5200, VM) == CHAIN);
    machine_equal(cpu, CALLER, signature, signature_length);
    prepare_directory(cpu);
    CHECK(invoke(cpu, &fixture, CONTROL, STOP, 0, 0, VM) == STOP);
    check_directory(cpu, &fixture);
    CHECK(invoke(cpu, &fixture, CONTROL, STOP, 0, 0, VM) == STOP);
    machine_put(cpu, IFS + 0x30, 0x12345678);
    CHECK(invoke(cpu, &fixture, CONTROL, STOP, 3, 0, VM) == STOP);
    CHECK(machine_get(cpu, IFS + 0x30) == 0x12345678);
    UC(uc_close(cpu));
    puts("PASS real adapter instructions: view bounds, caller/VM filtering, chaining, one-shot pairing, original code preservation");
}

void run_rmm(machine_bytes payload, machine_bytes original)
{
    const size_t length = 0x26c9 - 0x2693;
    run_rmm_signature(payload, machine_slice(original, 0x2693, length), length);
}

void run_rmm_unit(machine_bytes payload)
{
    /* The fixed instructions identify the caller; placeholder operands model
       relocation and ensure that these bytes do not belong to the signature. */
    static const uint8_t caller[] = {
        0x0f,0xb7,0x4d,0x3c,0xc1,0xe1,0x04,0x0f,0xb7,0x45,0x00,0x03,
        0xc8,0x03,0x4b,0x04,0x89,0x0d,0xcc,0xcc,0xcc,0xcc,
        0xc6,0x45,0x1d,0x52,0xb8,0x21,0x00,0x00,0x00,
        0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,
        0x0f,0xb7,0x5d,0x38,0xc1,0xe3,0x04,0x0f,0xb7,0x4d,0x10,0x89,
        0xcc,0xcc,0xcc,0xcc,0xcc
    };
    run_rmm_signature(payload, caller, sizeof(caller));
}
