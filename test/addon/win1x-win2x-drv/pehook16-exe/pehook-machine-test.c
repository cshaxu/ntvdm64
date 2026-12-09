#include "machine.h"
#include <wchar.h>

enum { CODE = 0x20000, DATA = 0x30000, STACK = 0x40000, STOP = 0x10006 };
static const char program[] = "FIXTURE.EXE";
static const char launcher[] = "C:\\PATCH\\PEHOST.PIF";
static const char qualified[] = "C:\\GUEST\\FIXTURE.EXE";
static const char tail[] = "/z C:\\GUEST\\FIXTURE.EXE\r";
typedef struct {
    uint8_t data[128];
    unsigned cursor, length, opens, closes;
    int missing, long_path, exec_error, exited;
    unsigned execs, translations, result;
} dos_image;

static void dos(uc_engine *cpu, uint32_t vector, void *context)
{
    dos_image *file = context;
    uint16_t ax = (uint16_t)machine_reg(cpu, UC_X86_REG_AX);
    uint16_t dx = (uint16_t)machine_reg(cpu, UC_X86_REG_DX);
    uint32_t ds = machine_reg(cpu, UC_X86_REG_DS);
    uint32_t flags = machine_reg(cpu, UC_X86_REG_EFLAGS) & ~1u;
    CHECK(vector == 0x21 && ds == DATA >> 4);
    if (ax == 0x3d00) {
        machine_equal(cpu, DATA + dx, program, sizeof(program));
        ++file->opens;
        machine_set(cpu, UC_X86_REG_AX, file->missing ? 2 : 5);
        if (file->missing) flags |= 1;
    } else if (ax == 0x5307) {
        CHECK(!machine_reg(cpu, UC_X86_REG_BP) && !machine_reg(cpu, UC_X86_REG_SI));
        machine_set(cpu, UC_X86_REG_AX, 0);
    } else if (ax == 0x6000) {
        uint32_t destination = DATA + machine_reg(cpu, UC_X86_REG_DI);
        CHECK(machine_reg(cpu, UC_X86_REG_ES) == ds);
        machine_equal(cpu, DATA + machine_reg(cpu, UC_X86_REG_SI), program, sizeof(program));
        ++file->translations;
        if (file->long_path) {
            char path[121];
            memset(path, 'x', sizeof(path) - 1);
            path[sizeof(path) - 1] = 0;
            UC(uc_mem_write(cpu, destination, path, sizeof(path)));
        } else UC(uc_mem_write(cpu, destination, qualified, sizeof(qualified)));
    } else if (ax == 0x4b00) {
        uint32_t request = DATA + machine_reg(cpu, UC_X86_REG_BX);
        uint32_t parameter = DATA + machine_word(cpu, request + 2);
        uint8_t length = 0;
        ++file->execs;
        machine_equal(cpu, DATA + dx, launcher, sizeof(launcher));
        for (unsigned offset = 4; offset <= 12; offset += 4)
            CHECK(machine_word(cpu, request + offset) == ds);
        UC(uc_mem_read(cpu, parameter, &length, sizeof(length)));
        CHECK(length == sizeof(tail) - 2);
        machine_equal(cpu, parameter + 1, tail, sizeof(tail) - 1);
        if (file->exec_error) flags |= 1;
    } else if ((ax >> 8) == 0x4c) {
        file->exited = 1;
        file->result = ax & 255;
        UC(uc_emu_stop(cpu));
    } else {
        CHECK(machine_reg(cpu, UC_X86_REG_BX) == 5);
        if ((ax >> 8) == 0x3f) {
            unsigned requested = machine_reg(cpu, UC_X86_REG_CX);
            unsigned n = file->length - file->cursor;
            if (n > requested) n = requested;
            if (n) UC(uc_mem_write(cpu, DATA + dx, file->data + file->cursor, n));
            file->cursor += n;
            machine_set(cpu, UC_X86_REG_AX, n);
        } else if (ax == 0x4200) {
            CHECK(!machine_reg(cpu, UC_X86_REG_CX) && dx <= file->length);
            file->cursor = dx;
            machine_set(cpu, UC_X86_REG_AX, dx);
            machine_set(cpu, UC_X86_REG_DX, 0);
        } else {
            CHECK((ax >> 8) == 0x3e);
            ++file->closes;
        }
    }
    machine_set(cpu, UC_X86_REG_EFLAGS, flags);
}

static void check_image(machine_bytes fixture, dos_image file, int launch, unsigned expected_result, unsigned expected_execs)
{
    enum { ENTRY, CODE_FILE, CODE_SIZE, DATA_FILE, DATA_SIZE, TARGET, LAUNCH, LAUNCHER, SYMBOLS };
    uint16_t offsets[SYMBOLS];
    uc_engine *cpu = machine_open(UC_MODE_16, 0x100000);
    uc_hook hook;
    memcpy(offsets, machine_slice(fixture, fixture.size - sizeof(offsets), sizeof(offsets)), sizeof(offsets));
    CHECK(offsets[ENTRY] < offsets[CODE_SIZE] && offsets[TARGET] + sizeof(program) <= offsets[DATA_SIZE]);
    CHECK(offsets[LAUNCH] < offsets[CODE_SIZE] && offsets[LAUNCHER] + sizeof(launcher) <= offsets[DATA_SIZE]);
    UC(uc_mem_write(cpu, CODE, machine_slice(fixture, offsets[CODE_FILE], offsets[CODE_SIZE]), offsets[CODE_SIZE]));
    UC(uc_mem_write(cpu, DATA, machine_slice(fixture, offsets[DATA_FILE], offsets[DATA_SIZE]), offsets[DATA_SIZE]));
    UC(uc_mem_write(cpu, DATA + offsets[TARGET], program, sizeof(program)));
    UC(uc_mem_write(cpu, DATA + offsets[LAUNCHER], launcher, sizeof(launcher)));
    UC(uc_mem_write(cpu, 0x10000,
        (const uint8_t[]){0x9a, 0, 0, 0, 0x20, 0x90}, 6));
    /* A near return to the far-call caller leaves CS unchanged. Install a
       near-call wrapper in the loaded NE code segment and return from it. */
    CHECK(offsets[CODE_SIZE] < 0xff00);
    machine_put_word(cpu, 0x10001, 0xff00);
    UC(uc_mem_write(cpu, CODE + 0xff00, (const uint8_t[]){0xe8, 0, 0, 0xcb}, 4));
    machine_put_word(cpu, CODE + 0xff01, (uint16_t)(offsets[launch ? LAUNCH : ENTRY] - 0xff03));
    machine_set(cpu, UC_X86_REG_CS, 0x1000);
    machine_set(cpu, UC_X86_REG_DS, DATA >> 4);
    machine_set(cpu, UC_X86_REG_SS, STACK >> 4);
    machine_set(cpu, UC_X86_REG_SP, 0xfffe);
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)dos, &file, 1, 0));
    UC(uc_emu_start(cpu, 0x10000, STOP, 2000000, 100000));
    if (launch) {
        CHECK(file.exited && file.result == expected_result && file.execs == expected_execs);
        CHECK(file.translations == 1);
    } else {
        CHECK(!file.exited && !file.execs && !file.translations);
        CHECK(machine_reg(cpu, UC_X86_REG_CS) == 0x1000 && machine_reg(cpu, UC_X86_REG_SP) == 0xfffe);
        CHECK(machine_reg(cpu, UC_X86_REG_AX) == expected_result);
    }
    CHECK(file.opens == 1 && file.closes == (unsigned)!file.missing);
    UC(uc_close(cpu));
}

static void check_kind(machine_bytes fixture, dos_image file, unsigned kind)
{
    check_image(fixture, file, 0, kind, 0);
}

void run_pehook(machine_bytes payload)
{
    dos_image input = {0};
    input.missing = 1;
    check_kind(payload, input, 0);
    input.missing = 0;
    input.length = 64;
    memcpy(input.data, "MZ", 2);
    check_kind(payload, input, 0); /* Plain DOS MZ. */
    input.data[60] = 64;
    input.length = 66;
    memcpy(input.data + 64, "NE", 2);
    check_kind(payload, input, 1);
    memcpy(input.data + 64, "PE\0\0", 4);
    check_kind(payload, input, 0); /* Truncated PE. */
    input.length = 90;
    input.data[68] = 0x4c; input.data[69] = 1;  /* i386 */
    input.data[86] = 2;                       /* executable */
    input.data[88] = 0x0b; input.data[89] = 1;  /* PE32 */
    check_kind(payload, input, 2);
    input.data[68] = 0x64; input.data[69] = 0x86;  /* AMD64 */
    check_kind(payload, input, 0);                /* PE32 mismatch */
    input.data[89] = 2;
    check_kind(payload, input, 2);
    check_image(payload, input, 1, 0, 1);
    input.exec_error = 1;
    check_image(payload, input, 1, 1, 1);
    input.exec_error = 0;
    input.long_path = 1;
    check_image(payload, input, 1, 1, 0);
    input.data[87] = 0x20;
    check_kind(payload, input, 0);                /* DLL */
    puts("PASS PEHOOK16 image classification, launch parameters and refusal");
}
