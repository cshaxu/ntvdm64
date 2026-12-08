#include "machine.h"

enum { DRIVER = 0x20000, DOS_ENTRY = 0x70100, FLAG = 0x713cc, RETURN = 0x2ff00 };
enum { OLD21, DOSDATA, FLAGOFF, PATH, MATCHED, ARMED, EXEC_HOOK, INSPECT, REQUEST, INTERRUPT, OFFSET_COUNT };

typedef struct {
    uc_engine *cpu;
    machine_bytes input;
    const uint32_t *symbols;
    size_t position;
    uint32_t execs, exec_flag, break_state;
    int opened, reject_exec, break_exec, short_read, discard_stack;
} dos_machine;

static void vector(uc_engine *cpu, unsigned number, uint32_t target)
{
    machine_put(cpu, number * 4, target);
}

static void jump_far(uc_engine *cpu, uint32_t target)
{
    machine_set(cpu, UC_X86_REG_CS, target >> 16);
    machine_set(cpu, UC_X86_REG_IP, target & 0xffff);
}

static unsigned stack(uc_engine *cpu)
{
    return machine_reg(cpu, UC_X86_REG_SS) * 16 + machine_reg(cpu, UC_X86_REG_SP);
}

static void push(uc_engine *cpu, uint32_t value)
{
    machine_set(cpu, UC_X86_REG_SP, (machine_reg(cpu, UC_X86_REG_SP) - 2) & 0xffff);
    machine_put_word(cpu, stack(cpu), (uint16_t)value);
}

static void interrupt(uc_engine *cpu, uint32_t number, void *user)
{
    unsigned ax = machine_reg(cpu, UC_X86_REG_AX);
    uint32_t flags = machine_reg(cpu, UC_X86_REG_EFLAGS);
    (void)user;
    if (number == 0x2f && ax == 0x1203) {
        machine_set(cpu, UC_X86_REG_DS, 0x7000);
        return;
    }
    if (number == 0x2f && ax == 0x4300) {
        machine_set(cpu, UC_X86_REG_AX, 0);
        return;
    }
    CHECK(number < 256);
    push(cpu, flags);
    push(cpu, machine_reg(cpu, UC_X86_REG_CS));
    push(cpu, machine_reg(cpu, UC_X86_REG_IP));
    machine_set(cpu, UC_X86_REG_EFLAGS, flags & ~0x300u);
    jump_far(cpu, machine_get(cpu, number * 4));
}

static unsigned byte_at(uc_engine *cpu, uint32_t address)
{
    uint8_t value;
    UC(uc_mem_read(cpu, address, &value, sizeof(value)));
    return value;
}

static void put_byte(uc_engine *cpu, uint32_t address, uint8_t value)
{
    UC(uc_mem_write(cpu, address, &value, sizeof(value)));
}

static void dos(uc_engine *cpu, uint64_t address, uint32_t size, void *user)
{
    dos_machine *m = user;
    unsigned ax, dx, target, count, location, flags;
    int error = 0;
    static const uint8_t zero[16] = {0};
    (void)size;
    if (address == RETURN) {
        UC(uc_emu_stop(cpu));
        return;
    }
    if (address != DOS_ENTRY) return;
    ax = machine_reg(cpu, UC_X86_REG_AX);
    dx = machine_reg(cpu, UC_X86_REG_DX);
    switch (ax >> 8) {
    case 0x33:
        CHECK(ax == 0x3300 || ax == 0x3301);
        if (ax == 0x3300) machine_set(cpu, UC_X86_REG_DX, m->break_state);
        else m->break_state = dx & 255;
        break;
    case 0x35:
        target = machine_get(cpu, (ax & 255) * 4);
        machine_set(cpu, UC_X86_REG_BX, target & 0xffff);
        machine_set(cpu, UC_X86_REG_ES, target >> 16);
        break;
    case 0x25:
        vector(cpu, ax & 255, (machine_reg(cpu, UC_X86_REG_DS) << 16) | dx);
        break;
    case 0x51:
        machine_set(cpu, UC_X86_REG_BX, 0x6000);
        break;
    case 0x3d:
        CHECK(!m->opened);
        m->opened = 1;
        m->position = 0;
        machine_set(cpu, UC_X86_REG_AX, 5);
        break;
    case 0x42:
        m->position = ((ax & 255) == 2 ? m->input.size : 0) +
            machine_reg(cpu, UC_X86_REG_CX) * 65536u + dx;
        machine_set(cpu, UC_X86_REG_AX, (uint32_t)m->position & 0xffff);
        machine_set(cpu, UC_X86_REG_DX, (uint32_t)m->position >> 16);
        break;
    case 0x3f:
        count = machine_reg(cpu, UC_X86_REG_CX);
        if (m->short_read && count) --count;
        if (m->position >= m->input.size) count = 0;
        else if (count > m->input.size - m->position) count = (unsigned)(m->input.size - m->position);
        if (count) {
            target = machine_reg(cpu, UC_X86_REG_DS) * 16 + dx;
            UC(uc_mem_write(cpu, target, m->input.data + m->position, count));
        }
        m->position += count;
        machine_set(cpu, UC_X86_REG_AX, count);
        break;
    case 0x3e:
        CHECK(m->opened);
        m->opened = 0;
        break;
    case 0x4b:
        CHECK(ax == 0x4b00);
        m->exec_flag = byte_at(cpu, FLAG);
        ++m->execs;
        location = stack(cpu);
        CHECK(machine_get(cpu, location) == 0x2000ff00);
        if (m->break_exec) {
            push(cpu, machine_reg(cpu, UC_X86_REG_EFLAGS));
            push(cpu, 0x9000);
            push(cpu, 0);
            jump_far(cpu, machine_get(cpu, 0x23 * 4));
            return;
        }
        put_byte(cpu, FLAG, 0);
        if (!m->reject_exec) machine_put(cpu, 0x6000e, machine_get(cpu, 0x23 * 4));
        if (m->discard_stack) {
            UC(uc_mem_write(cpu, location, zero, sizeof(zero)));
            machine_set(cpu, UC_X86_REG_SS, 0x5000);
            machine_set(cpu, UC_X86_REG_SP, 0x800);
            jump_far(cpu, 0x2000ff00);
            return;
        }
        error = m->reject_exec;
        machine_set(cpu, UC_X86_REG_AX, error ? 2 : 0);
        break;
    default:
        fprintf(stderr, "Unexpected fixture DOS call %04x\n", ax);
        exit(1);
    }
    location = stack(cpu) + 4;
    flags = machine_word(cpu, location);
    machine_put_word(cpu, location, (uint16_t)((flags & ~1u) | error));
    jump_far(cpu, 0x90000000);
}

static void init(dos_machine *m, machine_bytes input, machine_bytes driver, machine_bytes ntdos,
                 const uint32_t *symbols)
{
    static const uint8_t trampoline[] = {0xeb, 0x03, 0xe8, 0, 0, 0x2e, 0xff, 0x2e, 0x20, 0};
    static const char filename[] = "C:\\WINDOWS\\SYSTEM\\renamed.exe";
    uc_hook code_hook, intr_hook;
    *m = (dos_machine){0};
    m->symbols = symbols;
    m->input = input;
    m->break_state = 1;
    m->cpu = machine_open(UC_MODE_16, 0x200000);
    UC(uc_mem_write(m->cpu, DRIVER, driver.data, driver.size));
    put_byte(m->cpu, 0x90000, 0xcf);
    put_byte(m->cpu, RETURN, 0xf4);
    machine_put(m->cpu, DRIVER + symbols[OLD21], 0x70000100);
    machine_put_word(m->cpu, DRIVER + symbols[DOSDATA], 0x7000);
    machine_put_word(m->cpu, DRIVER + symbols[FLAGOFF], 0x13cc);
    machine_put(m->cpu, DRIVER + symbols[PATH], 0x30000000);
    UC(uc_mem_write(m->cpu, 0x30000, filename, sizeof(filename)));
    vector(m->cpu, 0x21, 0x70000100);
    vector(m->cpu, 0x23, 0x90000000);
    vector(m->cpu, 0x2f, 0x90000000);
    UC(uc_mem_write(m->cpu, DOS_ENTRY, trampoline, sizeof(trampoline)));
    machine_put(m->cpu, 0x70020, 0x80000100);
    UC(uc_mem_write(m->cpu, 0x80000, ntdos.data, ntdos.size));
    UC(uc_hook_add(m->cpu, &code_hook, UC_HOOK_CODE, (void *)(uintptr_t)dos, m, 1, 0));
    UC(uc_hook_add(m->cpu, &intr_hook, UC_HOOK_INTR, (void *)(uintptr_t)interrupt, m, 1, 0));
}

static void run(dos_machine *m, unsigned label, unsigned ax)
{
    uc_engine *cpu = m->cpu;
    machine_set(cpu, UC_X86_REG_CS, 0x2000);
    machine_set(cpu, UC_X86_REG_DS, label == EXEC_HOOK ? 0x3000 : 0x2000);
    machine_set(cpu, UC_X86_REG_ES, 0x3000);
    machine_set(cpu, UC_X86_REG_SS, 0x4000);
    machine_set(cpu, UC_X86_REG_SP, 0xff00);
    machine_set(cpu, UC_X86_REG_EFLAGS, 0x202);
    if (label == EXEC_HOOK) {
        machine_set(cpu, UC_X86_REG_AX, ax);
        machine_set(cpu, UC_X86_REG_DX, 0);
        push(cpu, 0x202);
    }
    if (label != INSPECT) push(cpu, 0x2000);
    push(cpu, 0xff00);
    machine_set(cpu, UC_X86_REG_IP, m->symbols[label]);
    UC(uc_emu_start(cpu, DRIVER + m->symbols[label], 0, 0, 2000000));
    CHECK(machine_reg(cpu, UC_X86_REG_CS) == 0x2000 && machine_reg(cpu, UC_X86_REG_IP) == 0xff00);
    CHECK(!m->opened && m->break_state == 1);
}

void run_krnl_unit(machine_bytes driver)
{
    static const uint8_t stub[] = {
        0x0e,0x1f,0xbe,0x00,0x01,0x81,0xc6,0xff,0x01,0x81,0xe6,0x00,0xfe,0x2e,0x81,0x3c,'N','E'
    };
    static const uint8_t exports[] = "\x0a" "EXITKERNEL\x02\0"
        "\x0a" "GETVERSION\x03\0" "\x08" "INITTASK\x5b\0";
    static const size_t mutants[] = { 0, 0x40d, 0x41e, 0x461, 0x503, 0x204 };
    uint8_t sample[0x540] = { 'M', 'Z' }, dummy_dos = 0;
    machine_bytes input = { sample, sizeof(sample) }, ntdos = { &dummy_dos, 1 };
    uint32_t offsets[OFFSET_COUNT];
    dos_machine m;
    memcpy(offsets, machine_slice(driver, driver.size - sizeof(offsets), sizeof(offsets)), sizeof(offsets));
    for (unsigned i = 0; i < OFFSET_COUNT; ++i) CHECK(offsets[i] < driver.size - sizeof(offsets));
    CHECK(driver.size <= 0xff00);
    sample[8] = 0x20;
    sample[61] = 4;
    memcpy(sample + 0x200, stub, sizeof(stub));
    memcpy(sample + 0x400, "NE", 2);
    sample[0x40d] = 0x80;  /* Library, one segment, no imports and OS=Windows. */
    sample[0x41c] = 1;
    sample[0x420] = sizeof(exports);
    sample[0x422] = 0x40;
    sample[0x426] = 0x60;
    sample[0x42d] = 5;
    sample[0x436] = 2;
    memcpy(sample + 0x460, "\x06" "KERNEL\0\0", 9);
    memcpy(sample + 0x500, exports, sizeof(exports));
    init(&m, input, driver, ntdos, offsets);
    run(&m, INSPECT, 0);
    CHECK(byte_at(m.cpu, DRIVER + offsets[MATCHED]) == 1);
    UC(uc_close(m.cpu));
    for (unsigned i = 0; i < _countof(mutants); ++i) {
        sample[mutants[i]] ^= 0x80;
        init(&m, input, driver, ntdos, offsets);
        run(&m, INSPECT, 0);
        CHECK(!byte_at(m.cpu, DRIVER + offsets[MATCHED]));
        UC(uc_close(m.cpu));
        sample[mutants[i]] ^= 0x80;
    }
    puts("PASS KRNLEXEC recognizes the bounded kernel NE contract and rejects six mutations");
}

void run_krnl(machine_bytes driver, int argc, wchar_t **argv)
{
    static const struct { const char *name; size_t offset; uint8_t value; } mutations[] = {
        {"module", 0x461, 'X'}, {"stub", 0x200, 0x90}, {"align", 0x204, 3},
        {"exports", 0x42c, 0}, {"imports", 0x41e, 1}, {"hidden", 0x3d, 0},
    };
    static const char *cases[] = {"short-read", "exec-rejected", "ctrl-c", "nonlocal-exec-return",
        "preclassified-no-hook-ownership", "preserve-new-vector-owner", "preserve-unrelated-psp-vector"};
    static const char *locators[] = {"unique", "duplicate", "corrupt"};
    static const uint8_t request[32] = {0};
    uint32_t offsets[OFFSET_COUNT];
    int i, kernel_count;
    machine_bytes table, ntdos, base = {0}, sample, input;
    dos_machine m;
    CHECK(argc >= 12);
    table = machine_read(argv[0]);
    CHECK(table.size == sizeof(offsets));
    memcpy(offsets, table.data, sizeof(offsets));
    free(table.data);
    for (i = 0; i < OFFSET_COUNT; ++i) CHECK(offsets[i] < driver.size);
    CHECK(driver.size <= 0xff00);
    ntdos = machine_read(argv[1]);
    CHECK(ntdos.size >= 0x32ec && ntdos.size <= 0xe000);
    kernel_count = _wtoi(argv[2]);
    CHECK(kernel_count >= 6 && kernel_count <= argc - 6);

    printf("{\"result\":\"pass\",\"cases\":[");
    for (i = 3; i < argc; ++i) {
        int kernel = i - 3 < kernel_count;
        sample = machine_read(argv[i]);
        if (kernel) {
            static const uint8_t pointer[] = {0, 4, 0, 0};
            CHECK(sample.size > 0x461);
            memcpy(sample.data + 60, pointer, sizeof(pointer));
        }
        init(&m, sample, driver, ntdos, offsets);
        run(&m, INSPECT, 0);
        CHECK(byte_at(m.cpu, DRIVER + offsets[MATCHED]) == (unsigned)kernel);
        UC(uc_close(m.cpu));
        if (kernel) {
            init(&m, sample, driver, ntdos, offsets);
            run(&m, EXEC_HOOK, 0x4b00);
            CHECK(m.execs == 1 && m.exec_flag == 1 && byte_at(m.cpu, FLAG) == 0);
            CHECK(machine_reg(m.cpu, UC_X86_REG_EFLAGS) & 0x200);
            run(&m, EXEC_HOOK, 0x3500);
            CHECK(machine_get(m.cpu, 0x23 * 4) == 0x90000000);
            CHECK(machine_get(m.cpu, 0x6000e) == 0x90000000);
            CHECK(!byte_at(m.cpu, DRIVER + offsets[ARMED]));
            UC(uc_close(m.cpu));
        }
        if (i == 3) base = sample;
        else free(sample.data);
        printf("%s{\"inputIndex\":%d,\"recognized\":%s}", i == 3 ? "" : ",", i - 3,
            kernel ? "true,\"execFlag\":1" : "false");
    }

    input.size = base.size;
    input.data = malloc(base.size);
    CHECK(input.data);
    for (i = -1; i < (int)_countof(mutations); ++i) {
        if (i < 0) input.size = 70;
        else {
            input.size = base.size;
            memcpy(input.data, base.data, base.size);
            input.data[mutations[i].offset] = mutations[i].value;
        }
        if (i < 0) memcpy(input.data, base.data, input.size);
        init(&m, input, driver, ntdos, offsets);
        run(&m, INSPECT, 0);
        CHECK(!byte_at(m.cpu, DRIVER + offsets[MATCHED]));
        UC(uc_close(m.cpu));
        printf(",{\"negative\":\"%s\",\"rejected\":true}", i < 0 ? "truncated" : mutations[i].name);
    }
    free(input.data);

    for (i = 0; i < (int)_countof(cases); ++i) {
        init(&m, base, driver, ntdos, offsets);
        m.short_read = i == 0;
        m.reject_exec = i == 1;
        m.break_exec = i == 2;
        m.discard_stack = i == 3;
        if (i == 4) put_byte(m.cpu, FLAG, 1);
        run(&m, i == 0 ? INSPECT : EXEC_HOOK, 0x4b00);
        if (m.reject_exec) CHECK(machine_reg(m.cpu, UC_X86_REG_EFLAGS) & 1);
        if (i == 5) vector(m.cpu, 0x23, 0x91000020);
        if (i == 6) machine_put(m.cpu, 0x6000e, 0x92000030);
        if (i != 0 && i != 4) run(&m, EXEC_HOOK, 0x3500);
        if (i == 0) CHECK(!byte_at(m.cpu, DRIVER + offsets[MATCHED]));
        else CHECK(!byte_at(m.cpu, DRIVER + offsets[ARMED]));
        if (i == 1 || i == 2) CHECK(!byte_at(m.cpu, FLAG));
        if (i == 3 || i == 4) CHECK(machine_get(m.cpu, 0x23 * 4) == 0x90000000);
        if (i == 5) {
            CHECK(machine_get(m.cpu, 0x23 * 4) == 0x91000020);
            CHECK(machine_get(m.cpu, 0x6000e) == 0x90000000);
        }
        if (i == 6) CHECK(machine_get(m.cpu, 0x6000e) == 0x92000030);
        UC(uc_close(m.cpu));
        printf(",{\"case\":\"%s\",\"pass\":true}", cases[i]);
    }
    free(base.data);

    for (i = 0; i < (int)_countof(locators); ++i) {
        unsigned status;
        init(&m, (machine_bytes){0}, driver, ntdos, offsets);
        if (i == 1) UC(uc_mem_write(m.cpu, 0x8e000, machine_slice(ntdos, 0x32ac, 64), 64));
        if (i == 2) put_byte(m.cpu, 0x832ac, ntdos.data[0x32ac] ^ 1);
        machine_put(m.cpu, DRIVER + offsets[REQUEST], 0x30000100);
        UC(uc_mem_write(m.cpu, 0x30100, request, sizeof(request)));
        run(&m, INTERRUPT, 0);
        status = machine_word(m.cpu, 0x30103);
        CHECK(status == (i == 0 ? 0x100u : 0x810cu));
        UC(uc_close(m.cpu));
        printf(",{\"locator\":\"%s\",\"status\":\"0x%x\"}", locators[i], status);
    }
    free(ntdos.data);
    printf("]}\n");
}
