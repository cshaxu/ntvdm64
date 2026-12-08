#include "machine.h"

enum { PREPARE, PATH_BUFFER, OPERATION, VOLUME_CAPACITY, EXEC_PM, PREVIOUS_PM, SYMBOLS };
enum { CLIENT = 0x40000, BUFFER = 0x41000, REQUEST = BUFFER + 1024, REQUEST_SIZE = 1156,
       PRIOR_HANDLER = 0x42000, OWNER_THREAD = 0x43000 };

static void owner_services(uc_engine *cpu, uint32_t vector, void *context)
{
    unsigned *calls = context;
    const uint32_t ip = machine_reg(cpu, UC_X86_REG_EIP);
    CHECK(vector == 0x20);
    const uint32_t expected[] = { 0x10103, 0x10108, 0x10108 };
    CHECK(*calls < sizeof(expected) / sizeof(expected[0]) && machine_get(cpu, ip) == expected[*calls]);
    machine_set(cpu, UC_X86_REG_EAX, OWNER_THREAD);
    machine_set(cpu, UC_X86_REG_EDI, OWNER_THREAD);
    machine_set(cpu, UC_X86_REG_EIP, ip + 4);
    ++*calls;
}

static void verify_routes(uc_engine *cpu, const uint32_t *offsets)
{
    static const struct {
        uint16_t interrupt, function, handle, cx, si;
        int selected;
    } cases[] = {
        {0x20, 0x716c, 0, 0, 0, 0}, {0x21, 0x7100, 0, 0, 0, 0},
        {0x21, 0x716c, 0, 0, 0, 1}, {0x21, 0x7160, 0, 3, 0, 0},
        {0x21, 0x7160, 0, 0x8002, 0, 1}, {0x21, 0x714e, 0, 0x16, 1, 0},
        {0x21, 0x714e, 0, 0x06, 0, 0}, {0x21, 0x714e, 0, 0x16, 0, 1},
        {0x21, 0x714f, 0x4001, 0, 1, 0}, {0x21, 0x714f, 1, 0, 0, 0},
        {0x21, 0x714f, 0x4001, 0, 0, 1}, {0x21, 0x71a1, 1, 0, 0, 0},
        {0x21, 0x71a1, 0x4001, 0, 0, 1}
    };
    static const uint8_t prior[] = { 0xb8, 0x7b, 0, 0, 0, 0xc3 }; /* mov eax,123; ret */
    unsigned calls = 0;
    uc_hook hook;
    machine_put(cpu, offsets[PREVIOUS_PM], PRIOR_HANDLER);
    UC(uc_mem_write(cpu, PRIOR_HANDLER, prior, sizeof(prior)));
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)owner_services, &calls, 1, 0));
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        calls = 0;
        machine_set(cpu, UC_X86_REG_EAX, cases[i].interrupt);
        machine_put_word(cpu, CLIENT + 4, cases[i].si);
        machine_put_word(cpu, CLIENT + 0x10, cases[i].handle);
        machine_put_word(cpu, CLIENT + 0x18, cases[i].cx);
        machine_put_word(cpu, CLIENT + 0x1c, cases[i].function);
        machine_put(cpu, CLIENT + 0x2c, 0x202);
        machine_put_word(cpu, OWNER_THREAD + 0x34, 0x9876);
        machine_call32(cpu, offsets[EXEC_PM]);
        CHECK(calls == (cases[i].selected ? 3u : 0u));
        CHECK(machine_reg(cpu, UC_X86_REG_EAX) == (cases[i].selected ? 0x21u : 123u));
        CHECK(machine_word(cpu, CLIENT + 0x1c) == (cases[i].selected ? 5 : cases[i].function));
        CHECK(machine_get(cpu, CLIENT + 0x2c) == (cases[i].selected ? 0x203u : 0x202u));
        CHECK(machine_word(cpu, OWNER_THREAD + 0x34) == (cases[i].selected ? 5 : 0x9876));
    }
}

void run_lfncmp(machine_bytes payload)
{
    static const struct { uint16_t operation, mode, action; } cases[] = {
        { 1, 0xab21, 0x3412 },
        { 4, 0x0021, 0x3412 },
        { 7, 0x0043, 0x3412 },
        { 8, 0xab21, 1 }
    };
    uint32_t offsets[SYMBOLS];
    uc_engine *cpu = machine_open(UC_MODE_32, 0x100000);
    uint8_t input[REQUEST_SIZE + 1], expected[REQUEST_SIZE + 1];
    memcpy(offsets, machine_slice(payload, payload.size - sizeof(offsets), sizeof(offsets)), sizeof(offsets));
    CHECK(payload.size < CLIENT);
    for (unsigned i = 0; i < SYMBOLS; ++i) CHECK(offsets[i] + 4 <= payload.size);
    UC(uc_mem_write(cpu, 0, payload.data, payload.size));
    machine_put(cpu, offsets[PATH_BUFFER], BUFFER);
    machine_put_word(cpu, CLIENT + 0x10, 0xab21);
    machine_put_word(cpu, CLIENT + 0x14, 0x3412);
    machine_put_word(cpu, CLIENT + 0x18, 0xef43);
    machine_set(cpu, UC_X86_REG_EBP, CLIENT);
    memset(input, 0xa5, sizeof(input));
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const uint16_t header[] = { REQUEST_SIZE, 2, cases[i].operation, cases[i].mode, 0xef43, cases[i].action };
        UC(uc_mem_write(cpu, REQUEST, input, sizeof(input)));
        machine_put(cpu, offsets[OPERATION], cases[i].operation);
        machine_call32(cpu, offsets[PREPARE]);
        CHECK(machine_reg(cpu, UC_X86_REG_EDI) == REQUEST);
        CHECK(machine_get(cpu, offsets[VOLUME_CAPACITY]) == 0xef43);
        memset(expected, 0, sizeof(expected));
        memcpy(expected, header, sizeof(header));
        expected[REQUEST_SIZE] = 0xa5;
        machine_equal(cpu, REQUEST, expected, sizeof(expected));
    }
    verify_routes(cpu, offsets);
    UC(uc_close(cpu));
    puts("PASS LFNCMP95 request ABI, operation fields and INT 21 routing");
}
