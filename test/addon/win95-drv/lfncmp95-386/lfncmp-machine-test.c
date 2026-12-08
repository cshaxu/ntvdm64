#include "machine.h"

enum { PREPARE, PATH_BUFFER, OPERATION, VOLUME_CAPACITY, SYMBOLS };
enum { CLIENT = 0x40000, BUFFER = 0x41000, REQUEST = BUFFER + 1024, REQUEST_SIZE = 1156 };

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
    UC(uc_close(cpu));
    puts("PASS LFNCMP95 request ABI and operation-specific field conversion");
}
