#include "machine.h"
#include <wchar.h>

enum {
    DRIVER = 0x20000, DRIVER_SEGMENT = DRIVER >> 4,
    REQUEST = 0x30000, REQUEST_SEGMENT = REQUEST >> 4,
    STACK_SEGMENT = 0x5000, STOP = 0x10006, SFT = 0x40000, SFT_COUNT = 8,
    CON = SFT + 0x200, LIST = 0x41000, NUL_DEVICE = LIST + 0x22, PRIOR = 0x42000
};
enum fixture { DEVICE_NORMAL, DEVICE_DUPLICATE, DEVICE_WRONG_STRIDE, DEVICE_NO_BACKEND };
typedef struct {
    int fatcmp95, vector_sets, sft_calls;
    enum fixture fixture;
    uint16_t vector_mask, int21_entry;
    int vdd_calls, geometry_calls;
} device_services;

static void service_interrupt(uc_engine *cpu, uint32_t vector, void *context)
{
    device_services *services = context;
    uint16_t ax = (uint16_t)machine_reg(cpu, UC_X86_REG_AX);
    uint32_t flags = machine_reg(cpu, UC_X86_REG_EFLAGS);
    if (vector == 0x13) {
        CHECK(services->fatcmp95 && (services->vector_mask & 1));
        CHECK(ax == 0x0800 && machine_reg(cpu, UC_X86_REG_DX) == 0x80);
        ++services->geometry_calls;
        if (services->fixture == DEVICE_NO_BACKEND) {
            machine_set(cpu, UC_X86_REG_AX, 0xaa00);
            machine_set(cpu, UC_X86_REG_EFLAGS, flags | 1u);
        } else {
            machine_set(cpu, UC_X86_REG_AX, 0);
            machine_set(cpu, UC_X86_REG_CX, 0xff7f);
            machine_set(cpu, UC_X86_REG_DX, 0x0f08);
            machine_set(cpu, UC_X86_REG_EFLAGS, flags & ~1u);
        }
        return;
    }
    if (vector == 0x2f && services->fatcmp95 && ax == 0xd7a1) {
        machine_set(cpu, UC_X86_REG_AX, services->fixture == DEVICE_DUPLICATE ? 0x4d13 : 0);
        return;
    }
    if (vector == 0x2f && ax == 0x1216 && !services->fatcmp95) {
        unsigned slot = machine_reg(cpu, UC_X86_REG_BX);
        ++services->sft_calls;
        machine_set(cpu, UC_X86_REG_EFLAGS, slot >= SFT_COUNT ? flags | 1 : flags & ~1u);
        /* Put the array after a header so a short stride tests the
           difference between entries, independent of segment offset. */
        machine_set(cpu, UC_X86_REG_ES, (SFT >> 4) - 1);
        machine_set(cpu, UC_X86_REG_DI, 16 + slot * (services->fixture == DEVICE_WRONG_STRIDE ? 32 : 33));
        return;
    }
    CHECK(vector == 0x21);
    if ((ax >> 8) == 0x52 && !services->fatcmp95) {
        machine_set(cpu, UC_X86_REG_ES, LIST >> 4);
        machine_set(cpu, UC_X86_REG_BX, 0);
    } else if ((ax >> 8) == 0x35) {
        machine_set(cpu, UC_X86_REG_BX, 0x1111);
        machine_set(cpu, UC_X86_REG_ES, 0x2222);
    } else {
        CHECK((ax >> 8) == 0x25);
        CHECK(machine_reg(cpu, UC_X86_REG_DS) == DRIVER_SEGMENT);
        CHECK(machine_reg(cpu, UC_X86_REG_DX) != 0);
        ++services->vector_sets;
        switch (ax & 0xff) {
        case 0x13: services->vector_mask |= 1; break;
        case 0x21:
            services->vector_mask |= 2;
            services->int21_entry = (uint16_t)machine_reg(cpu, UC_X86_REG_DX);
            break;
        case 0x25: services->vector_mask |= 4; break;
        case 0x26: services->vector_mask |= 8; break;
        case 0x2f: services->vector_mask |= 16; break;
        default: CHECK(0);
        }
    }
}

static void register_vdd(uc_engine *cpu, uint64_t address, uint32_t size, void *context)
{
    device_services *services = context;
    uint8_t bop[4];
    static const uint8_t register_opcode[] = {0xc4, 0xc4, 0x58, 0};
    (void)size;
    CHECK(address >= DRIVER && address < DRIVER + 65532);
    UC(uc_mem_read(cpu, address, bop, sizeof(bop)));
    if (memcmp(bop, register_opcode, sizeof(bop))) return;
    CHECK(services->fatcmp95 && (services->fixture == DEVICE_NORMAL || services->fixture == DEVICE_NO_BACKEND));
    {
        char name[13];
        uint32_t segment = machine_reg(cpu, UC_X86_REG_ES) << 4;
        UC(uc_mem_read(cpu, segment + machine_reg(cpu, UC_X86_REG_SI), name, sizeof("W9XFAT.DLL")));
        CHECK(!memcmp(name, "W9XFAT.DLL", sizeof("W9XFAT.DLL")));
        UC(uc_mem_read(cpu, segment + machine_reg(cpu, UC_X86_REG_DI), name, 8));
        CHECK(!memcmp(name, "FatInit", 8));
        UC(uc_mem_read(cpu, segment + machine_reg(cpu, UC_X86_REG_BX), name, 12));
        CHECK(!memcmp(name, "FatDispatch", 12));
    }
    ++services->vdd_calls;
    machine_set(cpu, UC_X86_REG_AX, 1);
    machine_set(cpu, UC_X86_REG_EFLAGS, (machine_reg(cpu, UC_X86_REG_EFLAGS) & ~1u) |
        (services->fixture == DEVICE_NO_BACKEND ? 1u : 0u));
    machine_set(cpu, UC_X86_REG_IP, (uint16_t)(address + sizeof(bop)));
}

static void driver_call(uc_engine *cpu, uint16_t entry)
{
    const uint8_t far_call[] = {0x9a, (uint8_t)entry, (uint8_t)(entry >> 8), 0, 0x20, 0x90};
    UC(uc_mem_write(cpu, 0x10000, far_call, sizeof(far_call)));
    UC(uc_ctl_remove_cache(cpu, 0x10000, STOP));
    machine_set(cpu, UC_X86_REG_CS, 0x1000);
    machine_set(cpu, UC_X86_REG_SS, STACK_SEGMENT);
    machine_set(cpu, UC_X86_REG_SP, 0xfffe);
    UC(uc_emu_start(cpu, 0x10000, STOP, 2000000, 100000));
    CHECK(machine_reg(cpu, UC_X86_REG_CS) == 0x1000);
    CHECK(machine_reg(cpu, UC_X86_REG_SP) == 0xfffe);
}

/* Execute the installed hook, including its predecessor and interrupt stack.
 * The unsupported DOS call does not initialize the caller-owned DPB buffer. */
static void check_extended_dpb(uc_engine *cpu, uint16_t entry)
{
    static const struct {
        uint16_t input, output, expected;
        uint8_t carry, fill, expected_carry;
    } cases[] = {
        {0x7302, 0x7300, 1, 0, 0, 1},
        {0x7302, 0x7300, 1, 0, 0xa5, 1},
        {0x7302, 0x7300, 1, 0, 0x3f, 1},
        {0x7302, 0, 0, 0, 0x3f, 0},
        {0x7302, 5, 5, 1, 0xa5, 1},
        {0x7303, 0x7300, 0x7300, 0, 0xa5, 0}
    };
    const uint32_t predecessor = (0x2222u << 4) + 0x1111;
    uint8_t call[] = {0x9c, 0x9a, (uint8_t)entry, (uint8_t)(entry >> 8), 0, 0x20, 0x90};
    unsigned index;
    UC(uc_mem_write(cpu, 0x10000, call, sizeof(call)));
    UC(uc_ctl_remove_cache(cpu, 0x10000, 0x10007));
    for (index = 0; index < sizeof(cases) / sizeof(cases[0]); index++) {
        uint8_t stub[] = {0xb8, (uint8_t)cases[index].output,
            (uint8_t)(cases[index].output >> 8), cases[index].carry ? 0xf9 : 0xf8, 0xca, 2, 0};
        uint8_t before[64], after[64];
        memset(before, cases[index].fill, sizeof(before));
        UC(uc_mem_write(cpu, REQUEST, before, sizeof(before)));
        UC(uc_mem_write(cpu, predecessor, stub, sizeof(stub)));
        UC(uc_ctl_remove_cache(cpu, predecessor, predecessor + sizeof(stub)));
        machine_set(cpu, UC_X86_REG_CS, 0x1000);
        machine_set(cpu, UC_X86_REG_SS, STACK_SEGMENT);
        machine_set(cpu, UC_X86_REG_SP, 0xfffe);
        machine_set(cpu, UC_X86_REG_AX, cases[index].input);
        machine_set(cpu, UC_X86_REG_BX, 0x1234);
        machine_set(cpu, UC_X86_REG_CX, 63);
        machine_set(cpu, UC_X86_REG_DX, 3);
        machine_set(cpu, UC_X86_REG_DS, 0x4321);
        machine_set(cpu, UC_X86_REG_ES, REQUEST_SEGMENT);
        machine_set(cpu, UC_X86_REG_DI, 0);
        machine_set(cpu, UC_X86_REG_BP, 0x5678);
        machine_set(cpu, UC_X86_REG_EFLAGS, 0x602);
        UC(uc_emu_start(cpu, 0x10000, 0x10007, 2000000, 100000));
        CHECK(machine_reg(cpu, UC_X86_REG_AX) == cases[index].expected);
        CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) == (0x602u | cases[index].expected_carry));
        CHECK(machine_reg(cpu, UC_X86_REG_SP) == 0xfffe);
        CHECK(machine_reg(cpu, UC_X86_REG_BP) == 0x5678);
        CHECK(machine_reg(cpu, UC_X86_REG_BX) == 0x1234);
        CHECK(machine_reg(cpu, UC_X86_REG_CX) == 63 && machine_reg(cpu, UC_X86_REG_DX) == 3);
        CHECK(machine_reg(cpu, UC_X86_REG_DS) == 0x4321);
        CHECK(machine_reg(cpu, UC_X86_REG_ES) == REQUEST_SEGMENT && !machine_reg(cpu, UC_X86_REG_DI));
        UC(uc_mem_read(cpu, REQUEST, after, sizeof(after)));
        CHECK(!memcmp(before, after, sizeof(before)));
    }
}

static void check_device(machine_bytes image, int fatcmp95, uint8_t command, enum fixture fixture,
                         uint16_t status)
{
    /* Live CON, free, busy, NUL, remote, regular file, owned chain, live CON. */
    static const uint16_t refs[SFT_COUNT] = {1, 0, 0xffff, 1, 1, 1, 1, 2};
    static const uint16_t flags[SFT_COUNT] = {0x80, 0x80, 0x80, 0x80, 0x8080, 0, 0x80, 0x80};
    uint8_t expected[SFT_COUNT * 33], actual[sizeof(expected)];
    unsigned i;
    uc_engine *cpu = machine_open(UC_MODE_16, 0x100000);
    device_services services = {0};
    uint8_t request[32];
    uint16_t strategy, interrupt;
    uc_hook int_hook, bop_hook;
    CHECK(image.size > 18 && image.size < 65532);
    UC(uc_mem_write(cpu, DRIVER, image.data, image.size));
    strategy = machine_word(cpu, DRIVER + 6);
    interrupt = machine_word(cpu, DRIVER + 8);
    CHECK(strategy < image.size && interrupt < image.size && strategy != interrupt);
    memset(request, 0xa5, sizeof(request));
    request[0] = sizeof(request);
    request[2] = command;
    UC(uc_mem_write(cpu, REQUEST, request, sizeof(request)));
    for (i = 0; i < SFT_COUNT; ++i) {
        unsigned entry = SFT + i * 33;
        machine_put_word(cpu, entry, refs[i]);
        machine_put_word(cpu, entry + 5, flags[i]);
        machine_put(cpu, entry + 7, i == 3 ? ((LIST >> 4) << 16) + 0x22 : (CON >> 4) << 16);
    }
    machine_put(cpu, SFT + 6 * 33 + 0x17, 0x12345678);
    UC(uc_mem_read(cpu, SFT, expected, sizeof(expected)));
    if (!fatcmp95 && status == 0x0100) {
        memcpy(expected + 0x17, "CON ", 4);
        memcpy(expected + 7 * 33 + 0x17, "CON ", 4);
    }
    machine_put(cpu, NUL_DEVICE, (CON >> 4) << 16);
    machine_put(cpu, CON, fixture == DEVICE_DUPLICATE ? (PRIOR >> 4) << 16 : 0xffffffffu);
    machine_put(cpu, PRIOR, 0xffffffffu);
    machine_put_word(cpu, NUL_DEVICE + 4, 0x8004);
    machine_put_word(cpu, CON + 4, 0x8000);
    machine_put_word(cpu, PRIOR + 4, 0x8000);
    UC(uc_mem_write(cpu, NUL_DEVICE + 10, "NUL     ", 8));
    UC(uc_mem_write(cpu, CON + 10, "CON     ", 8));
    UC(uc_mem_write(cpu, PRIOR + 10, "SFTCON$ ", 8));
    services.fatcmp95 = fatcmp95;
    services.fixture = fixture;
    machine_put_word(cpu, 0x475, 0xa503); /* Existing count and adjacent BDA byte. */
    UC(uc_hook_add(cpu, &int_hook, UC_HOOK_INTR, (void *)(uintptr_t)service_interrupt, &services, 1, 0));
    if (fatcmp95)
        UC(uc_hook_add(cpu, &bop_hook, UC_HOOK_CODE, (void *)(uintptr_t)register_vdd,
            &services, DRIVER, DRIVER + image.size - 1));
    machine_set(cpu, UC_X86_REG_ES, REQUEST_SEGMENT);
    machine_set(cpu, UC_X86_REG_BX, 0);
    driver_call(cpu, strategy);
    machine_set(cpu, UC_X86_REG_EAX, 0x12345678);
    machine_set(cpu, UC_X86_REG_DS, 0x4321);
    machine_set(cpu, UC_X86_REG_ES, 0x1234);
    machine_set(cpu, UC_X86_REG_EFLAGS, 0x647);
    driver_call(cpu, interrupt);
    CHECK(machine_word(cpu, REQUEST + 3) == status);
    CHECK(services.geometry_calls == (fatcmp95 && status == 0x0100));
    CHECK(machine_word(cpu, 0x475) == (fatcmp95 && !command && fixture == DEVICE_NORMAL ? 0xa508 : 0xa503));
    CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 0x12345678);
    CHECK(machine_reg(cpu, UC_X86_REG_DS) == 0x4321 && machine_reg(cpu, UC_X86_REG_ES) == 0x1234);
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) == 0x647);
    UC(uc_mem_read(cpu, SFT, actual, sizeof(actual)));
    CHECK(!memcmp(expected, actual, sizeof(expected)));
    if (command) {
        CHECK(machine_word(cpu, REQUEST + 14) == 0xa5a5);
        CHECK(!services.vector_sets && !services.vdd_calls && !services.sft_calls);
    } else {
        CHECK(machine_word(cpu, REQUEST + 16) == DRIVER_SEGMENT);
        if (status != 0x0100) {
            CHECK(!machine_word(cpu, REQUEST + 14));
            CHECK(!services.vector_sets && !services.vdd_calls);
            CHECK(services.sft_calls == (fixture == DEVICE_WRONG_STRIDE ? 2 : 0));
        } else {
            CHECK(machine_word(cpu, REQUEST + 14) && machine_word(cpu, REQUEST + 14) < image.size);
            CHECK(services.vector_sets == (fatcmp95 ? 5 : 1));
            CHECK(services.vector_mask == (fatcmp95 ? 31 : 2));
            CHECK(services.vdd_calls == fatcmp95);
            if (fatcmp95) check_extended_dpb(cpu, services.int21_entry);
        }
    }
    UC(uc_close(cpu));
}

void run_dos_device(machine_bytes payload, int fatcmp95)
{
    check_device(payload, fatcmp95, 1, DEVICE_NORMAL, 0x8103);
    check_device(payload, fatcmp95, 0, DEVICE_DUPLICATE, 0x810c);
    if (!fatcmp95) check_device(payload, 0, 0, DEVICE_WRONG_STRIDE, 0x810c);
    else check_device(payload, 1, 0, DEVICE_NO_BACKEND, 0x0100);
    check_device(payload, fatcmp95, 0, DEVICE_NORMAL, 0x0100);
    printf("PASS %s DOS request, duplicate refusal and initialization\n", fatcmp95 ? "W9XFAT" : "SFTCON");
}
