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
    int dos_only, missing, long_path, exec_error, exited;
    unsigned execs, translations, result, original_dos;
} dos_image;

static void dos(uc_engine *cpu, uint32_t vector, void *context)
{
    dos_image *file = context;
    uint16_t ax = (uint16_t)machine_reg(cpu, UC_X86_REG_AX);
    uint16_t dx = (uint16_t)machine_reg(cpu, UC_X86_REG_DX);
    uint32_t ds = machine_reg(cpu, UC_X86_REG_DS);
    uint32_t flags = machine_reg(cpu, UC_X86_REG_EFLAGS) & ~1u;
    if (vector == 0x2f) {
        CHECK(file->original_dos && ax == 0xd74b && ds == DATA >> 4);
        CHECK(machine_reg(cpu, UC_X86_REG_CX) == 0x4456 && machine_reg(cpu, UC_X86_REG_SI) == 0x424d);
        CHECK(machine_reg(cpu, UC_X86_REG_ES) == ds);
        uint32_t block = DATA + machine_reg(cpu, UC_X86_REG_BX);
        CHECK(!machine_word(cpu, block) && machine_word(cpu, block + 4) == ds);
        CHECK(!(machine_word(cpu, DATA + machine_word(cpu, block + 2)) & 255));
        machine_equal(cpu, DATA + dx, program, sizeof(program));
        ++file->execs;
        if (file->exec_error) return;
        machine_set(cpu, UC_X86_REG_AX, file->dos_only ? 5 : 42);
        machine_set(cpu, UC_X86_REG_EFLAGS, flags | file->dos_only);
        return;
    }
    CHECK(vector == 0x21);
    if (ax == 0x4b00 && machine_reg(cpu, UC_X86_REG_CS) == 0x6000) {
        UC(uc_emu_stop(cpu));
        return;
    }
    CHECK(ds == DATA >> 4);
    if (ax == 0x3d00) {
        machine_equal(cpu, DATA + dx, program, sizeof(program));
        ++file->opens;
        machine_set(cpu, UC_X86_REG_AX, file->missing ? 2 : 5);
        if (file->missing) flags |= 1;
    } else if (ax == 0x3306) {
        CHECK(!machine_reg(cpu, UC_X86_REG_BX));
        if (file->original_dos == 3) machine_set(cpu, UC_X86_REG_AX, 0x33ff);
        else machine_set(cpu, UC_X86_REG_BX, file->original_dos ? 0x1606 : 0x3205);
    } else if (ax == 0x5307) {
        CHECK(!file->original_dos);
        CHECK(!machine_reg(cpu, UC_X86_REG_BP) && !machine_reg(cpu, UC_X86_REG_SI));
        machine_set(cpu, UC_X86_REG_AX, file->dos_only);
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
        CHECK(!file->original_dos);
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

enum { ENTRY, CODE_FILE, CODE_SIZE, DATA_FILE, DATA_SIZE, TARGET, LAUNCH, LAUNCHER, PARSE, ARGUMENT, OBSERVE, OWNER, PREVIOUS, BUSY, SYMBOLS };
static uc_engine *load_image(machine_bytes fixture, uint16_t offsets[SYMBOLS], unsigned routine)
{
    uc_engine *cpu = machine_open(UC_MODE_16, 0x100000);
    const size_t bytes = SYMBOLS * sizeof(uint16_t);
    memcpy(offsets, machine_slice(fixture, fixture.size - bytes, bytes), bytes);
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
    machine_put_word(cpu, CODE + 0xff01, (uint16_t)(offsets[routine] - 0xff03));
    machine_set(cpu, UC_X86_REG_CS, 0x1000);
    machine_set(cpu, UC_X86_REG_DS, DATA >> 4);
    machine_set(cpu, UC_X86_REG_SS, STACK >> 4);
    machine_set(cpu, UC_X86_REG_SP, 0xfffe);
    return cpu;
}

static void check_argument(machine_bytes fixture, const char *input, const char *expected)
{
    uint16_t offsets[SYMBOLS];
    uc_engine *cpu = load_image(fixture, offsets, PARSE);
    const uint32_t target = DATA + offsets[TARGET];
    machine_put(cpu, DATA + offsets[ARGUMENT], 0x50000000);
    UC(uc_mem_write(cpu, 0x50000, input, strlen(input) + 1));
    machine_put(cpu, target + 120, 0xa5a5a5a5);
    UC(uc_emu_start(cpu, 0x10000, STOP, 2000000, 100000));
    CHECK(machine_reg(cpu, UC_X86_REG_SP) == 0xfffe && machine_reg(cpu, UC_X86_REG_DS) == DATA >> 4);
    CHECK(machine_get(cpu, target + 120) == 0xa5a5a5a5);
    CHECK((machine_reg(cpu, UC_X86_REG_EFLAGS) & 1) == (unsigned)!expected);
    if (expected) machine_equal(cpu, target, expected, strlen(expected) + 1);
    else CHECK((machine_reg(cpu, UC_X86_REG_AX) != 0) == (strlen(input) >= 120));
    UC(uc_close(cpu));
}

static void check_resident(machine_bytes fixture, dos_image file, unsigned busy, unsigned tail_length, int redirect)
{
    uint16_t offsets[SYMBOLS];
    uc_engine *cpu = load_image(fixture, offsets, OBSERVE);
    uc_hook hook;
    /* Old DOS entry returns from nested calls with carry. Stop at the
       original EXEC instead of running the substituted program. */
    UC(uc_mem_write(cpu, 0x60000, (const uint8_t[]){0xcd, 0x21, 0xca, 2, 0}, 5)); /* INT 21h, RETF 2 */
    machine_put(cpu, CODE + offsets[PREVIOUS], 0x60000000);
    machine_put_word(cpu, CODE + offsets[OWNER], DATA >> 4);
    UC(uc_mem_write(cpu, CODE + offsets[BUSY], &busy, 1));
    machine_set(cpu, UC_X86_REG_AX, 0x4b00);
    machine_set(cpu, UC_X86_REG_DS, 0x5000);
    machine_set(cpu, UC_X86_REG_ES, 0x5100);
    machine_set(cpu, UC_X86_REG_DX, 0x10);
    machine_set(cpu, UC_X86_REG_BX, 0x20);
    UC(uc_mem_write(cpu, 0x50010, program, sizeof(program)));
    machine_put(cpu, 0x51022, 0x51000040);
    machine_put_word(cpu, 0x51040, (uint16_t)tail_length);
    machine_put_word(cpu, 0x5102c, 0x5100);
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)dos, &file, 1, 0));
    machine_set(cpu, UC_X86_REG_CS, CODE >> 4);
    UC(uc_emu_start(cpu, CODE + offsets[OBSERVE], 0x6000a, 2000000, 100000));
    CHECK(machine_reg(cpu, UC_X86_REG_CS) == 0x6000 && machine_reg(cpu, UC_X86_REG_SP) == 0xfffe);
    CHECK(machine_reg(cpu, UC_X86_REG_AX) == 0x4b00);
    machine_equal(cpu, CODE + offsets[BUSY], &busy, 1);
    CHECK(file.opens == (unsigned)(!busy && !tail_length) && file.closes == file.opens);
    if (redirect) {
        CHECK(machine_reg(cpu, UC_X86_REG_DS) == DATA >> 4 && machine_reg(cpu, UC_X86_REG_ES) == DATA >> 4);
        CHECK(machine_reg(cpu, UC_X86_REG_DX) == offsets[LAUNCHER]);
        uint32_t args = DATA + machine_reg(cpu, UC_X86_REG_BX);
        uint32_t address = DATA + machine_word(cpu, args + 2);
        CHECK(machine_word(cpu, args + 4) == DATA >> 4);
        CHECK(machine_word(cpu, args + 12) == 0x5100);
        CHECK((machine_word(cpu, address) & 255u) == sizeof(qualified) - 1);
        machine_equal(cpu, address + 1, tail + 3, sizeof(qualified));
    } else {
        CHECK(machine_reg(cpu, UC_X86_REG_DS) == 0x5000 && machine_reg(cpu, UC_X86_REG_ES) == 0x5100);
        CHECK(machine_reg(cpu, UC_X86_REG_DX) == 0x10 && machine_reg(cpu, UC_X86_REG_BX) == 0x20);
    }
    UC(uc_close(cpu));
}

static void check_image(machine_bytes fixture, dos_image file, int launch, unsigned expected_result, unsigned expected_execs)
{
    uint16_t offsets[SYMBOLS];
    uc_engine *cpu = load_image(fixture, offsets, launch ? LAUNCH : ENTRY);
    uc_hook hook;
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)dos, &file, 1, 0));
    UC(uc_emu_start(cpu, 0x10000, STOP, 2000000, 100000));
    if (launch) {
        CHECK(file.exited && file.result == expected_result && file.execs == expected_execs);
        CHECK(file.translations == (unsigned)(!file.dos_only && !file.original_dos));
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
    char name[128];
    memset(name, 'x', sizeof(name));
    name[127] = 0;
    check_argument(payload, name, NULL);
    name[120] = 0;
    check_argument(payload, name, NULL);
    name[119] = 0;
    check_argument(payload, name, name);
    check_argument(payload, "", NULL);
    check_argument(payload, " \t\r", NULL);
    check_argument(payload, " \t\"A B.EXE\"\r", "A B.EXE");
    check_argument(payload, "  FIXTURE.EXE\tother", program);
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
    check_resident(payload, input, 0, 0, 0);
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
    check_resident(payload, input, 0, 0, 1);
    check_resident(payload, input, 1, 0, 0);
    check_resident(payload, input, 0, 1, 0);
    for (unsigned major = 3; major <= 6; major += 3) {
        input.original_dos = major;
        check_resident(payload, input, 0, 0, 1);
        check_image(payload, input, 1, 42, 1);
        input.dos_only = 1;
        check_image(payload, input, 1, 1, 1);
        input.dos_only = 0;
        input.exec_error = 1;
        check_image(payload, input, 1, 1, 1);
        input.exec_error = 0;
    }
    input.original_dos = 0;
    input.dos_only = 1;
    check_resident(payload, input, 0, 0, 0);
    check_image(payload, input, 1, 1, 0);
    input.dos_only = 0;
    input.exec_error = 1;
    check_image(payload, input, 1, 1, 1);
    input.exec_error = 0;
    input.long_path = 1;
    check_image(payload, input, 1, 1, 0);
    input.data[87] = 0x20;
    check_kind(payload, input, 0);                /* DLL */
    puts("PASS PEHOOK16 image classification, launch parameters and refusal");
}
