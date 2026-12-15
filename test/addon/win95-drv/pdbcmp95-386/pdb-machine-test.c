#include "machine.h"

enum {
    CONTROL, AREA, THREAD, SERVICE, DIAGNOSTIC, READY, FAULT, CALLS, PRIOR, PA, PT, IR, CR, IH, AC,
    DEBUG_INPUT, DISPLAY_PDBS, PREVIOUS_DEBUG, DEBUG_CALLS, REAL_INIT, PAGE_IO, PREV_IO, SYMBOL_COUNT
};
enum { VM = 0x50000, DOS = 0x60000, VMM = 0x100000, STACK = 0x180000, STOP = 0x190000, LOAD = 0x200000 };

typedef struct {
    uc_engine *cpu;
    uint32_t symbols[SYMBOL_COUNT];
    uint32_t notice[4];
    unsigned fatals, fail, steps, ios;
    size_t debug_length;
    char debug[4096];
} pdb_machine;

static void debug_char(pdb_machine *fixture, char value)
{
    CHECK(fixture->debug_length + 1 < sizeof(fixture->debug));
    fixture->debug[fixture->debug_length++] = value;
}

static void interrupt(uc_engine *cpu, uint32_t number, void *user)
{
    pdb_machine *fixture = user;
    uint32_t ip = machine_reg(cpu, UC_X86_REG_EIP);
    uint32_t service = machine_get(cpu, ip);
    uint32_t pointer, sp;
    char value;
    CHECK(number == 0x20);
    switch (service) {
    case 0x100be:
        ++fixture->fatals;
        UC(uc_emu_stop(cpu));
        return;
    case 0x10001:
        machine_set(cpu, UC_X86_REG_EBX, VM);
        break;
    case 0x100c3:
        debug_char(fixture, (char)machine_reg(cpu, UC_X86_REG_EAX));
        break;
    case 0x100c2:
        pointer = machine_reg(cpu, UC_X86_REG_ESI);
        do {
            UC(uc_mem_read(cpu, pointer++, &value, 1));
            if (value) debug_char(fixture, value);
        } while (value);
        break;
    case 0x10004:
        machine_set(cpu, UC_X86_REG_EFLAGS, machine_reg(cpu, UC_X86_REG_EFLAGS) & ~0x40u);
        break;
    case 0x15000e:
    case 0x15800d:
        fixture->notice[0] = service;
        fixture->notice[1] = machine_reg(cpu, UC_X86_REG_EDX);
        fixture->notice[2] = machine_reg(cpu, UC_X86_REG_ECX);
        fixture->notice[3] = machine_reg(cpu, UC_X86_REG_ESI);
        if (service == 0x15800d) {
            sp = machine_reg(cpu, UC_X86_REG_ESP);
            machine_set(cpu, UC_X86_REG_EIP, machine_get(cpu, sp));
            machine_set(cpu, UC_X86_REG_ESP, sp + 4);
            return;
        }
        break;
    case 0x1004a:
        break;
    case 0x100a8:
        CHECK(++fixture->steps == 1);
        machine_set(cpu, UC_X86_REG_EAX, fixture->fail == 1 ? 0 : 0x90000);
        break;
    case 0x10090:
        service = machine_reg(cpu, UC_X86_REG_EAX);
        if (fixture->fail) {
            static const uint32_t order[] = {0, 0x10084, 0x10041, 0x10142, 0x100a7,
                0x10129, 0x1013b, 0x10041, 0x1000b, 0x100c4};
            CHECK(fixture->steps < _countof(order) && service == order[fixture->steps]);
            if (++fixture->steps == fixture->fail) {
                machine_set(cpu, UC_X86_REG_EFLAGS, machine_reg(cpu, UC_X86_REG_EFLAGS) | 1u);
                break;
            }
            if (fixture->steps == 3) fixture->ios = machine_reg(cpu, UC_X86_REG_ESI);
            if (fixture->steps == 8) {
                CHECK(fixture->ios >= LOAD);
                machine_set(cpu, UC_X86_REG_ESI, fixture->ios);
                machine_set(cpu, UC_X86_REG_EFLAGS, machine_reg(cpu, UC_X86_REG_EFLAGS) & ~1u);
                break;
            }
        }
        machine_set(cpu, UC_X86_REG_ESI, service == 0x10142 ? VMM : service == 0x100c4 ? 0x110010 : 0x110000);
        machine_set(cpu, UC_X86_REG_EFLAGS, machine_reg(cpu, UC_X86_REG_EFLAGS) & ~1u);
        break;
    default:
        fprintf(stderr, "Unexpected fixture VMM service %08x\n", service);
        exit(1);
    }
    machine_set(cpu, UC_X86_REG_EIP, ip + 4);
}

static void run(pdb_machine *fixture, unsigned entry, uint32_t target, uint32_t handle, size_t limit)
{
    uc_engine *cpu = fixture->cpu;
    machine_put(cpu, STACK, target);
    machine_put(cpu, STACK + 4, STOP);
    machine_set(cpu, UC_X86_REG_ESP, STACK);
    machine_set(cpu, UC_X86_REG_EBX, handle);
    UC(uc_emu_start(cpu, fixture->symbols[entry], target, 0, limit));
    if (machine_reg(cpu, UC_X86_REG_EIP) != target && !fixture->fatals) {
        fprintf(stderr, "PDB fixture entry %u returned to %08x, expected %08x\n", entry,
            machine_reg(cpu, UC_X86_REG_EIP), target);
        exit(1);
    }
}

static void current_psp(uc_engine *cpu, uint32_t number, void *user)
{
    CHECK(number == 0x21 && machine_reg(cpu, UC_X86_REG_AH) == 0x51);
    machine_set(cpu, UC_X86_REG_BX, *(const uint16_t *)user);
}

static void real_init_cases(machine_bytes payload, uint32_t offset)
{
    enum { BASE = 0x20000, RETURN_IP = 0x4000 };
    static const struct {
        uint16_t boundary, owner, span, page;
        uint8_t first, last;
    } cases[] = {
        {0x87ff, 0x8800, 0x17ff, 0x87, 'M', 'M'},
        {0x9fff, 8, 0x2800, 0x9f, 'M', 'M'},
        {0x72ff, 0x7300, 1, 0x72, 'M', 'Z'},
        {0x87fe, 0x8800, 1, 0, 'M', 'M'},
        {0x87ff, 0, 1, 0, 'M', 'Z'},
        {0x87ff, 0x3100, 1, 0, 'M', 'Z'},
        {0x87ff, 8, 1, 0, 'M', '?'},
        {0x87ff, 8, 1, 0, 'Z', 'M'},
        {0x87ff, 8, 1, 0, '?', 'M'},
        {0xa0ff, 8, 1, 0, 'M', 'M'}
    };
    uint16_t psp = 0x3100;
    uc_engine *cpu = machine_open(UC_MODE_16, 0x110000);
    uc_hook intr;
    UC(uc_hook_add(cpu, &intr, UC_HOOK_INTR, (void *)(uintptr_t)current_psp, &psp, 1, 0));
    CHECK(offset < payload.size && payload.size - offset < RETURN_IP);
    UC(uc_mem_write(cpu, BASE, payload.data + offset, payload.size - offset));
    for (unsigned i = 0; i < _countof(cases) + 3; ++i) {
        unsigned j = i < _countof(cases) ? i : 0;
        uint32_t first = (psp - 1u) << 4, free_block = 0x41000;
        uint32_t last = (uint32_t)cases[j].boundary << 4;
        uint16_t size = cases[j].boundary - 0x4101;
        uint8_t before[16];
        if (i == _countof(cases)) size = 0xffff; /* carry on add */
        if (i == _countof(cases) + 1) size = 0xbeff; /* wrap on increment */
        machine_put(cpu, first, cases[j].first | ((uint32_t)psp << 8));
        if (i == _countof(cases) + 2) machine_put_word(cpu, first + 1, 8);
        machine_put_word(cpu, first + 3, 0x1000);
        machine_put(cpu, free_block, 'M');
        machine_put_word(cpu, free_block + 3, size);
        machine_put(cpu, last, cases[j].last | ((uint32_t)cases[j].owner << 8));
        machine_put_word(cpu, last + 3, cases[j].span);
        UC(uc_mem_read(cpu, last, before, sizeof(before)));
        machine_set(cpu, UC_X86_REG_CS, BASE >> 4);
        machine_set(cpu, UC_X86_REG_DS, BASE >> 4);
        machine_set(cpu, UC_X86_REG_ES, 0x1234);
        machine_set(cpu, UC_X86_REG_SS, 0x1000);
        machine_set(cpu, UC_X86_REG_SP, 0x8000);
        machine_put_word(cpu, 0x18000, RETURN_IP);
        machine_set(cpu, UC_X86_REG_SI, 0xffff);
        machine_set(cpu, UC_X86_REG_EDX, 0xffffffff);
        UC(uc_emu_start(cpu, BASE, BASE + RETURN_IP, 1000000, 500));
        CHECK(machine_reg(cpu, UC_X86_REG_IP) == RETURN_IP && machine_reg(cpu, UC_X86_REG_SP) == 0x8002);
        CHECK(!machine_reg(cpu, UC_X86_REG_AX) && !machine_reg(cpu, UC_X86_REG_SI));
        CHECK(!machine_reg(cpu, UC_X86_REG_EDX) && machine_reg(cpu, UC_X86_REG_ES) == 0x1234);
        uint32_t list = machine_reg(cpu, UC_X86_REG_BX);
        if (i < _countof(cases) && cases[j].page) {
            CHECK(list && list + 4 <= payload.size - offset);
            CHECK(machine_get(cpu, BASE + list) == cases[j].page); /* word + terminator */
        } else CHECK(!list);
        machine_equal(cpu, last, before, sizeof(before));
    }
    UC(uc_close(cpu));
}

typedef struct { uint32_t pos, calls, fail; } page_file;

static void file_service(uc_engine *cpu, uint32_t number, void *user)
{
    page_file *f = user;
    unsigned ax = machine_reg(cpu, UC_X86_REG_AX);
    uint32_t flags = machine_reg(cpu, UC_X86_REG_EFLAGS) & ~1u;
    CHECK(number == 0x21 && machine_reg(cpu, UC_X86_REG_BX) == 6);
    if (++f->calls == f->fail) {
        machine_set(cpu, UC_X86_REG_EAX, 5);
        flags |= 1;
    } else if ((ax >> 8) == 0x3f) {
        f->pos += 512;
        machine_set(cpu, UC_X86_REG_EAX, 512);
    } else {
        CHECK(ax == 0x4201 || ax == 0x4200);
        if (ax == 0x4200)
            f->pos = (machine_reg(cpu, UC_X86_REG_CX) << 16) | machine_reg(cpu, UC_X86_REG_DX);
        machine_set(cpu, UC_X86_REG_DX, f->pos >> 16);
        machine_set(cpu, UC_X86_REG_AX, f->pos & 65535);
    }
    machine_set(cpu, UC_X86_REG_EFLAGS, flags);
}

static void page_cases(pdb_machine *fixture)
{
    uc_engine *cpu = fixture->cpu;
    const uint8_t pair[] = {
        0x6a,0x21,0xff,0x15,0,0,8,0,0x72,0x11,0x8b,0x55,0x10,0x8b,0x4d,0x14,
        0x8a,0x65,0x20,0x6a,0x21,0xff,0x15,0,0,8,0
    };
    const uint8_t service[] = {0xcd,0x21,0xc2,4,0};
    uc_hook hook;
    page_file file;
    machine_put(cpu, fixture->symbols[PREV_IO], 0x110080);
    machine_put(cpu, 0x80000, fixture->symbols[PAGE_IO]);
    UC(uc_mem_write(cpu, 0x110080, service, sizeof(service)));
    UC(uc_mem_write(cpu, 0x192000, pair, sizeof(pair)));
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)file_service, &file, 1, 0));
    for (unsigned n = 0; n <= 5; ++n) {
        file.pos = 0x189ab;
        file.calls = 0;
        file.fail = n;
        machine_set(cpu, UC_X86_REG_ESP, STACK);
        machine_set(cpu, UC_X86_REG_EBP, 0x70000);
        machine_put(cpu, 0x70020, 0x3f);
        machine_put(cpu, 0x70014, 4096);
        machine_set(cpu, UC_X86_REG_EBX, 6);
        machine_set(cpu, UC_X86_REG_EAX, 0x4200);
        machine_set(cpu, UC_X86_REG_ECX, 0);
        machine_set(cpu, UC_X86_REG_EDX, 0x2000);
        if (n == 5) machine_put(cpu, 0x192000 + 23, 0x80004);
        machine_put(cpu, 0x80004, fixture->symbols[PAGE_IO]);
        UC(uc_emu_start(cpu, 0x192000, 0x192000 + sizeof(pair), 0, 500));
        CHECK(machine_reg(cpu, UC_X86_REG_EIP) == 0x192000 + sizeof(pair));
        CHECK(machine_reg(cpu, UC_X86_REG_ESP) == STACK);
        CHECK((machine_reg(cpu, UC_X86_REG_EFLAGS) & 1) == (unsigned)(n > 0 && n < 5));
        CHECK(machine_reg(cpu, UC_X86_REG_AX) == (n > 0 && n < 5 ? 5u : 512u));
        CHECK(file.pos == (n >= 4 ? 0x2200u : 0x189abu));
        CHECK(file.calls == (n == 5 ? 2 : n == 1 || n == 2 ? n : 4));
    }
    UC(uc_hook_del(cpu, hook));
}

/* Isolated control tests. The two clients of 10041h must chain in order. */
static void core_cases(pdb_machine *f, machine_bytes payload)
{
    const uint32_t frame = 0x70000, slot = 0x80000;
    uc_engine *cpu = f->cpu;
    uc_hook hook;
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)interrupt, f, 1, 0));
    machine_put_word(cpu, 0x703, DOS >> 4);
    machine_put_word(cpu, VMM, 0x3d83);
    machine_put(cpu, VMM + 2, slot + 4);
    machine_put_word(cpu, VMM + 7, 0x5074);
    machine_put_word(cpu, VMM + 0x59, 0x158b);
    machine_put(cpu, VMM + 0x5b, slot);
    machine_put_word(cpu, VMM + 0x5f, 0xeaeb);
    for (unsigned fail = 1; fail <= 11; ++fail) {
        UC(uc_mem_write(cpu, LOAD, payload.data, payload.size));
        f->fail = fail;
        f->steps = f->fatals = f->ios = 0;
        machine_put(cpu, slot, DOS + 0x330);
        machine_put(cpu, slot + 4, 0);
        machine_set(cpu, UC_X86_REG_EAX, 0);
        run(f, CONTROL, STOP, VM, 3000);
        CHECK(f->steps == (fail > 10 ? 10 : fail));
        CHECK(f->fatals == (unsigned)(fail <= 10));
        CHECK(machine_get(cpu, slot) == DOS + (fail > 4 ? 0x332u : 0x330u));
    }
    CHECK(machine_get(cpu, f->symbols[READY]) == 33);
    CHECK(machine_get(cpu, 0x90000) == 0x434d4d52);
    CHECK(machine_get(cpu, 0x90020) == 0xffffffff);
    CHECK(machine_get(cpu, 0x90040) == 0x90000080);
    machine_set(cpu, UC_X86_REG_EBP, frame);
    static const uint32_t queries[][2] = {
        {0x7fe1, 0x434d4d52}, {0x7fe2, 0x41525354}, {0, 0x50424450}, {1, 0x50424450}
    };
    for (unsigned i = 0; i < _countof(queries); ++i) {
        machine_put(cpu, frame + 28, queries[i][0]);
        run(f, DIAGNOSTIC, STOP, VM, 100);
        CHECK(machine_get(cpu, frame + 28) == queries[i][1]);
    }
    machine_put(cpu, f->symbols[READY], 63);
    for (unsigned event = 0; event < 3; ++event) {
        machine_set(cpu, UC_X86_REG_EAX, event);
        run(f, CONTROL, STOP, VM, 100);
        CHECK(!f->fatals && f->steps == 10 && !(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    }
    machine_put(cpu, f->symbols[READY], 33);
    machine_set(cpu, UC_X86_REG_EAX, 2);
    run(f, CONTROL, STOP, VM, 100);
    CHECK(f->fatals == 1 && f->steps == 10);
    UC(uc_hook_del(cpu, hook));
}

void run_pdb_unit(machine_bytes payload, int merged)
{
    pdb_machine fixture = {0};
    uc_engine *cpu = machine_open(UC_MODE_32, 0x400000);
    fixture.cpu = cpu;
    memcpy(fixture.symbols, machine_slice(payload, payload.size - sizeof(fixture.symbols),
        sizeof(fixture.symbols)), sizeof(fixture.symbols));
    for (unsigned i = 0; i < SYMBOL_COUNT; ++i)
        CHECK(fixture.symbols[i] >= LOAD && fixture.symbols[i] - LOAD < payload.size - sizeof(fixture.symbols));
    real_init_cases(payload, fixture.symbols[REAL_INIT] - LOAD);
    CHECK(payload.size <= 0x200000);
    UC(uc_mem_write(cpu, LOAD, payload.data, payload.size));
    if (merged) {
        core_cases(&fixture, payload);
        UC(uc_close(cpu));
        puts("PASS W9XCORE reservation, hook order, partial initialization and diagnostics");
        return;
    }
    page_cases(&fixture);
    machine_put(cpu, fixture.symbols[PRIOR], STOP);
    machine_set(cpu, UC_X86_REG_EFLAGS, 0x247);
    run(&fixture, SERVICE, STOP, VM, 1000);
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) == 0x247);
    CHECK(machine_get(cpu, fixture.symbols[FAULT]) == 4);
    CHECK(machine_get(cpu, fixture.symbols[CALLS]) == 1);
    machine_put(cpu, fixture.symbols[FAULT], 0);
    machine_put(cpu, fixture.symbols[READY], 1);
    machine_set(cpu, UC_X86_REG_EFLAGS, 0x246);
    run(&fixture, SERVICE, STOP, VM, 1000);
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) == 0x246);
    CHECK(!machine_get(cpu, fixture.symbols[FAULT]));
    CHECK(machine_get(cpu, fixture.symbols[CALLS]) == 2);
    /* DOSMGR saves two adjacent DOS pointers before allocating the CB area.
     * Exercise both observed distances, a middle layout and rejected callers. */
    static const unsigned distances[] = {0x35, 0x2a, 0x30, 0x36, 0x29, 0x35, 0x35, 0x35, 0x35, 0x35};
    for (unsigned i = 0; i < sizeof(distances) / sizeof(distances[0]); ++i) {
        const uint32_t target = 0x12004e, slot = 0x80010, base = DOS + 0x10000;
        const uint32_t adjacent = slot + (i == 6 ? 8 : 4);
        const uint32_t initial = base + (i == 7 ? 0x334 : 0x330);
        uint8_t code[0x50] = {0};
        unsigned at = sizeof(code) - distances[i];
        memcpy(code + at, "\x8d\x81\x30\x03\x00\x00\xa3", 7);
        memcpy(code + at + 7, &slot, 4);
        memcpy(code + at + 11, "\x8d\x81\x23\x03\x00\x00\xa3", 7);
        memcpy(code + at + 18, &adjacent, 4);
        memcpy(code + sizeof(code) - 10, "\x6a\x00\x6a\x64", 4);
        if (i == 5) code[at + 13] = 0x30; /* duplicate */
        if (i == 8) code[sizeof(code) - 7] = 0;
        if (i == 9) code[at + 17] = 0;
        UC(uc_mem_write(cpu, target - sizeof(code), code, sizeof(code)));
        machine_put(cpu, fixture.symbols[PA], target);
        machine_put(cpu, fixture.symbols[READY], 0x3d);
        machine_put(cpu, fixture.symbols[FAULT], 0);
        machine_put_word(cpu, 0x703, DOS >> 4);
        machine_put(cpu, VM + 4, base - DOS);
        machine_put(cpu, slot, initial);
        machine_put(cpu, slot + 4, base + 0x323);
        for (unsigned repeat = 0; repeat < 2; ++repeat) {
            machine_set(cpu, UC_X86_REG_EFLAGS, 0x246);
            run(&fixture, AREA, target, VM, 1000);
            CHECK(machine_get(cpu, slot) == initial + (i < 3 ? 2u : 0u));
            CHECK(machine_get(cpu, slot + 4) == base + 0x323);
            CHECK(machine_get(cpu, fixture.symbols[READY]) == (i < 3 ? 0x3fu : 0x3du));
            CHECK(machine_get(cpu, fixture.symbols[FAULT]) == (i == 7 ? 8u : 0u));
            CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) == 0x246);
            machine_equal(cpu, target - sizeof(code), code, sizeof(code));
        }
    }
    /* Same original cache store, at both observed return distances and
     * an intermediate layout; unrelated or out-of-range stores stay intact. */
    for (unsigned scenario = 0; scenario < 6; ++scenario) {
        const unsigned distance[] = {0x45, 0x55, 0x4d, 0x56, 0x45, 0x55};
        const uint32_t target = 0x1300b6, slot = 0x80020;
        uint8_t code[0x70] = {0};
        unsigned at = 0x60 - distance[scenario];
        memcpy(code + at, "\x8d\x84\x01\x30\x03\x00\x00\xa3", 8);
        memcpy(code + at + 8, &slot, 4);
        if (scenario == 4) code[at] ^= 1;
        UC(uc_mem_write(cpu, target - 0x60, code, sizeof(code)));
        machine_put(cpu, fixture.symbols[PT], target);
        machine_put(cpu, fixture.symbols[READY], 0);
        machine_put(cpu, fixture.symbols[FAULT], 0);
        machine_put_word(cpu, 0x703, DOS >> 4);
        machine_put(cpu, VM + 4, 0);
        machine_put(cpu, slot, DOS + (scenario == 5 ? 0x334 : 0x330));
        machine_set(cpu, UC_X86_REG_EFLAGS, 0x246);
        run(&fixture, THREAD, target, VM, 1000);
        CHECK(machine_get(cpu, slot) == (uint32_t)DOS + (scenario < 3 ? 0x332u : scenario == 5 ? 0x334u : 0x330u));
        CHECK(machine_get(cpu, fixture.symbols[READY]) == (scenario < 3 ? 4u : 0u));
        CHECK(machine_get(cpu, fixture.symbols[FAULT]) == (scenario == 5 ? 0x10u : 0u));
        CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) == 0x246);
        machine_equal(cpu, target - 0x60, code, sizeof(code));
    }
    UC(uc_close(cpu));
    puts("PASS PDBCMP95 PSP chain, cache layouts, rejection and flag preservation");
}

void run_pdb(machine_bytes payload, machine_bytes original)
{
    static const uint8_t ret = 0xc3, nop = 0x90;
    static const uint8_t debug_key[] = {0xb0, 0x35, 0x0c, 0, 0xc3};
    static const uint8_t debug_cancel[] = {0xb0, 0x35, 0x38, 0xc0, 0xc3};
    static const uint8_t blank_command[41] = {0x20};
    static const uint32_t termination[] = {0x15000e, 0x2345, 0x4217, 0x23450};
    static const struct { unsigned symbol, target, slot, ready; } callers[] = {
        {AREA, 0x12004e, 0x80010, 35}, {THREAD, 0x1300b6, 0x80020, 39}
    };
    static const uint32_t relocations[][2] = {
        {VMM + 2, 0x80004}, {VMM + 0x5b, 0x80000},
        {VMM + 0x0c, 0x81000}, {VMM + 0x19, 0x82000}, {VMM + 0x24, 0x80008},
        {VMM + 0x3c, 0x80004}, {VMM + 0x47, 0x80004}, {0x80000, DOS + 0x330},
        {0x140024, 0x80100}, {0x140060, 0x80104}, {0x140085, 0x91000}, {0x140092, 0x80108},
        {0x150008, 0x80100}, {0x15000d, 0x80104}, {0x80100, DOS}, {0x80104, 0x100}, {0x80108, 0x90000}
    };
    pdb_machine fixture = {0};
    uc_engine *cpu;
    uc_hook intr;
    unsigned i;
    const uint32_t vm2 = 0x51000, frame = 0x70000, debug_return = 0x160080;
    uint8_t before[0x400], instructions[0x41];
    memcpy(fixture.symbols, machine_slice(payload, payload.size - sizeof(fixture.symbols),
        sizeof(fixture.symbols)), sizeof(fixture.symbols));
    CHECK(payload.size <= 0x200000);
    for (i = 0; i < SYMBOL_COUNT; ++i)
        CHECK(fixture.symbols[i] >= LOAD && fixture.symbols[i] - LOAD < payload.size - sizeof(fixture.symbols));
    fixture.cpu = cpu = machine_open(UC_MODE_32, 0x400000);
    UC(uc_mem_write(cpu, LOAD, payload.data, payload.size));
    UC(uc_mem_write(cpu, VMM, machine_slice(original, 0x24240, 0x61), 0x61));
    UC(uc_mem_write(cpu, 0x140000, machine_slice(original, 0x19f0f4, 0xc9), 0xc9));
    UC(uc_mem_write(cpu, 0x150000, machine_slice(original, 0x1af24a, 0x3a), 0x3a));
    for (i = 0; i < _countof(relocations); ++i) machine_put(cpu, relocations[i][0], relocations[i][1]);
    machine_put_word(cpu, 0x703, DOS >> 4);
    machine_put(cpu, DOS + 0x330, 0x12344567);
    UC(uc_mem_write(cpu, STOP, &ret, 1));
    UC(uc_mem_write(cpu, 0x110000, &ret, 1));
    UC(uc_mem_write(cpu, 0x110010, debug_key, sizeof(debug_key)));
    UC(uc_hook_add(cpu, &intr, UC_HOOK_INTR, (void *)(uintptr_t)interrupt, &fixture, 1, 0));
    machine_set(cpu, UC_X86_REG_EAX, 0);
    run(&fixture, CONTROL, STOP, VM, 1000);
    CHECK(machine_get(cpu, fixture.symbols[READY]) == 33 && !machine_get(cpu, fixture.symbols[FAULT]));
    CHECK(machine_get(cpu, 0x80000) == DOS + 0x332);

    /* Relocate the existing caller samples inside the private machine. */
    UC(uc_mem_write(cpu, 0x120000, machine_slice(original, 0x19c000, 0x4e), 0x4e));
    machine_put(cpu, 0x120020, 0x80010);
    machine_put(cpu, 0x12002b, 0x80014);
    UC(uc_mem_write(cpu, 0x13006b, machine_slice(original, 0x8b96b, 0x4b), 0x4b));
    machine_put(cpu, 0x130079, 0x80020);
    for (i = 0; i < _countof(callers); ++i) {
        const uint32_t target = callers[i].target, slot = callers[i].slot;
        UC(uc_mem_write(cpu, target, &ret, 1));
        machine_put(cpu, slot, DOS + 0x330);
        UC(uc_mem_read(cpu, DOS, before, sizeof(before)));
        UC(uc_mem_read(cpu, target - 0x40, instructions, sizeof(instructions)));
        machine_set(cpu, UC_X86_REG_EFLAGS, 0x246);
        run(&fixture, callers[i].symbol, target, VM, 1000);
        CHECK(machine_get(cpu, fixture.symbols[READY]) == callers[i].ready);
        CHECK(machine_get(cpu, slot) == DOS + 0x332 && !machine_get(cpu, fixture.symbols[FAULT]));
        machine_equal(cpu, DOS, before, sizeof(before));
        machine_equal(cpu, target - 0x40, instructions, sizeof(instructions));
        CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) == 0x246);
        run(&fixture, callers[i].symbol, target, VM, 1000);
        CHECK(machine_get(cpu, slot) == DOS + 0x332);
    }

    machine_set(cpu, UC_X86_REG_ECX, 0);
    run(&fixture, SERVICE, STOP, VM, 1000);
    CHECK((machine_reg(cpu, UC_X86_REG_EAX) & 0xffff) == 0x1234);
    machine_set(cpu, UC_X86_REG_EAX, 0x2345);
    machine_set(cpu, UC_X86_REG_ECX, 1);
    run(&fixture, SERVICE, STOP, VM, 1000);
    CHECK(machine_get(cpu, DOS + 0x330) == 0x23454567);

    machine_set(cpu, UC_X86_REG_EAX, 0x2f);
    machine_set(cpu, UC_X86_REG_ESI, 0x140000);
    run(&fixture, IR, STOP, VM, 1000);
    CHECK(machine_reg(cpu, UC_X86_REG_ESI) == fixture.symbols[IH]);
    CHECK(machine_get(cpu, fixture.symbols[READY]) == 47);
    machine_set(cpu, UC_X86_REG_ESI, 0x150000);
    run(&fixture, CR, STOP, VM, 1000);
    CHECK(machine_reg(cpu, UC_X86_REG_ESI) == fixture.symbols[AC]);
    CHECK(machine_get(cpu, fixture.symbols[READY]) == 63);
    machine_set(cpu, UC_X86_REG_EBP, frame);
    machine_put(cpu, VM + 0x100, 1);
    machine_put(cpu, DOS + 0x334, 0x42179999);
    run(&fixture, AC, STOP, VM, 1000);
    CHECK(machine_get(cpu, VM + 0x100) == 0x23450031);
    CHECK(fixture.notice[0] == 0x15800d && fixture.notice[1] == 0x2345);
    machine_put(cpu, frame + 28, 0x1122);
    run(&fixture, IH, STOP, VM, 1000);
    CHECK(!memcmp(fixture.notice, termination, sizeof(termination)));
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1);

    UC(uc_mem_write(cpu, 0x900af, "\x03" "abc\r", 5));
    UC(uc_mem_write(cpu, 0x91000, machine_slice(original, 0x1a00f5, 6), 6));
    UC(uc_mem_write(cpu, 0x92000, blank_command, sizeof(blank_command)));
    machine_put(cpu, frame + 60, 0x9200);
    machine_put(cpu, frame + 20, 0);
    machine_put(cpu, frame + 28, 0x4810);
    run(&fixture, IH, STOP, VM, 1000);
    machine_equal(cpu, 0x92000, "\x20\x03" "abc\r", 6);
    CHECK(!machine_get(cpu, frame + 28));
    machine_put(cpu, frame + 28, 0x4810);
    run(&fixture, IH, STOP, VM, 1000);
    machine_equal(cpu, 0x92000, "\x20\x04" "exit\r", 7);
    CHECK(machine_get(cpu, DOS + 0x330) == 0x23454567);
    machine_put_word(cpu, VM + 0x102, 0x9999);
    machine_put(cpu, frame + 28, 0x4810);
    UC(uc_mem_read(cpu, 0x92000, before, 40));
    run(&fixture, IH, STOP, VM, 1000);
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1);
    machine_equal(cpu, 0x92000, before, 40);

    machine_put(cpu, vm2 + 4, 0x10000);
    machine_put(cpu, DOS + 0x10330, 0x56787777);
    machine_put(cpu, vm2 + 0x100, 1);
    run(&fixture, AC, STOP, vm2, 1000);
    CHECK(machine_word(cpu, vm2 + 0x102) == 0x5678);
    CHECK(fixture.notice[1] == 0x5678 && fixture.notice[3] == 0x66780);
    machine_put_word(cpu, vm2 + 0x102, 0x9876);
    run(&fixture, AC, STOP, vm2, 1000);
    CHECK(machine_word(cpu, vm2 + 0x102) == 0x9876);
    CHECK(machine_word(cpu, DOS + 0x10330) == 0x7777);

    UC(uc_mem_write(cpu, debug_return, machine_slice(original, 0x199080, 0x108), 0x108));
    machine_put_word(cpu, 0x23450 + 0x16, 0x1234);
    machine_put_word(cpu, 0x23450 + 0x2c, 0x4321);
    machine_put_word(cpu, 0x12340 + 0x16, 0x1234);
    run(&fixture, DEBUG_INPUT, debug_return, VM, 100000);
    CHECK(strstr(fixture.debug, "PDB 2345 parent=1234 environment=4321"));
    CHECK(machine_get(cpu, fixture.symbols[DEBUG_CALLS]) == 1);
    CHECK(!(machine_reg(cpu, UC_X86_REG_EAX) & 255));
    CHECK(!(machine_reg(cpu, UC_X86_REG_EFLAGS) & 0x40));
    CHECK(machine_get(cpu, debug_return + 0x101) == 0x330);
    run(&fixture, DEBUG_INPUT, STOP, VM, 1000);
    CHECK(machine_get(cpu, fixture.symbols[DEBUG_CALLS]) == 1);
    CHECK((machine_reg(cpu, UC_X86_REG_EAX) & 255) == '5');
    UC(uc_mem_write(cpu, 0x110010, debug_cancel, sizeof(debug_cancel)));
    UC(uc_ctl_remove_cache(cpu, 0x110010, 0x110010 + sizeof(debug_cancel)));
    run(&fixture, DEBUG_INPUT, debug_return, VM, 1000);
    CHECK(machine_get(cpu, fixture.symbols[DEBUG_CALLS]) == 1);
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) & 0x40);

    machine_put(cpu, fixture.symbols[READY], 1);
    machine_put(cpu, 0x80010, DOS + 0x330);
    UC(uc_mem_write(cpu, 0x120019, &nop, 1));
    run(&fixture, AREA, callers[0].target, VM, 1000);
    CHECK(machine_get(cpu, fixture.symbols[READY]) == 1 && machine_get(cpu, 0x80010) == DOS + 0x330);
    machine_set(cpu, UC_X86_REG_EAX, 2);
    run(&fixture, CONTROL, STOP, VM, 1000);
    CHECK((machine_get(cpu, fixture.symbols[FAULT]) & 2) && fixture.fatals == 1);
    UC(uc_close(cpu));
    puts("{\"result\":\"pass\",\"scope\":\"mocked VMM service boundaries plus original PSP read/write instructions; not a guest boot\","
         "\"checks\":[\"three cache corrections\",\"DTA preserved\",\"PSP read/write\",\"one-shot\","
         "\"flags preserved\",\"unknown caller rejected\",\"incomplete init rejected\",\"callback registration\","
         "\"application ownership\",\"exit notification\",\"DOSKey first and repeated reads\","
         "\"qualified debug caller\",\"unqualified and cancelled debug input\"]}");
}
