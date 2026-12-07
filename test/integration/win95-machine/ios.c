#include "machine.h"

enum { ENTRY, CALLS, PREVIOUS, TABLE, DIAGNOSTIC, CONTROL, TABLE_SEEN, CALLER, SYMBOLS };
enum {
    ARTIFACT = 0x200000, DOS_CACHE = 0x123968, STACK = 0x80000, NESTED_STACK = 0x90000,
    STOP = 0x300000, RETURN = 0x121a58, HANDLER = 0x122ef9, OLD_HANDLER = 0x210000
};

static const int registers[] = {
    UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESI,
    UC_X86_REG_EDI, UC_X86_REG_EBP, UC_X86_REG_ESP, UC_X86_REG_EFLAGS, UC_X86_REG_EIP
};

typedef struct {
    uint32_t address;
    int interruptible;
} instruction;

typedef struct {
    instruction trace[200];
    size_t count;
    int reached;
} trace_run;

typedef struct {
    uint32_t entry, point;
    uint32_t saved[sizeof(registers) / sizeof(registers[0])];
    int started, nested, reached;
} nested_run;

typedef struct {
    uint32_t entry;
    int failure, called;
} install_run;

static uc_engine *fresh(machine_bytes payload, const uint32_t symbols[SYMBOLS])
{
    static const uint8_t signature[] = {0xe8,0xd2,0xfe,0xff,0xff,0xe8,0x9a,0x18,0,0,0x66,0xb8,0,0x3d};
    static const uint8_t query[] = {0xc6,0x45,0x1d,0x52,0xb8,0x21,0,0,0};
    uc_engine *cpu = machine_open(UC_MODE_32, 0x400000);
    UC(uc_mem_write(cpu, RETURN, signature, sizeof(signature)));
    UC(uc_mem_write(cpu, 0x1211cd, query, sizeof(query)));
    UC(uc_mem_write(cpu, ARTIFACT, payload.data, payload.size));
    machine_put(cpu, symbols[PREVIOUS], OLD_HANDLER);
    machine_put(cpu, DOS_CACHE, 0xdeadbeef);
    machine_put(cpu, STACK, RETURN);
    machine_set(cpu, UC_X86_REG_ESP, STACK);
    machine_set(cpu, UC_X86_REG_EFLAGS, 0x202);
    machine_set(cpu, UC_X86_REG_EAX, 0x2a);
    machine_set(cpu, UC_X86_REG_ESI, HANDLER);
    return cpu;
}

static void trace_instruction(uc_engine *cpu, uint64_t address, uint32_t size, void *context)
{
    trace_run *trace = context;
    (void)size;
    if (address == OLD_HANDLER) {
        trace->reached = 1;
        UC(uc_emu_stop(cpu));
        return;
    }
    CHECK(trace->count < sizeof(trace->trace) / sizeof(trace->trace[0]));
    trace->trace[trace->count++] = (instruction){ (uint32_t)address,
        (machine_reg(cpu, UC_X86_REG_EFLAGS) & 0x200u) != 0 };
}

static void nested_instruction(uc_engine *cpu, uint64_t address, uint32_t size, void *context)
{
    nested_run *run = context;
    size_t index;
    (void)size;
    if (address == OLD_HANDLER) {
        if (run->nested) {
            for (index = 0; index < sizeof(registers) / sizeof(registers[0]); ++index)
                machine_set(cpu, registers[index], run->saved[index]);
            run->nested = 0;
        } else {
            run->reached = 1;
            UC(uc_emu_stop(cpu));
        }
    } else if (address == run->point && !run->started) {
        for (index = 0; index < sizeof(registers) / sizeof(registers[0]); ++index)
            run->saved[index] = machine_reg(cpu, registers[index]);
        run->started = run->nested = 1;
        machine_put(cpu, NESTED_STACK, RETURN);
        machine_set(cpu, UC_X86_REG_ESP, NESTED_STACK);
        machine_set(cpu, UC_X86_REG_EAX, 0x2a);
        machine_set(cpu, UC_X86_REG_ESI, HANDLER);
        machine_set(cpu, UC_X86_REG_EIP, run->entry);
    }
}

static void install_service(uc_engine *cpu, uint32_t number, void *context)
{
    install_run *run = context;
    const uint32_t ip = machine_reg(cpu, UC_X86_REG_EIP);
    CHECK(number == 0x20 && machine_get(cpu, ip) == 0x10090);
    CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 0x10041);
    CHECK(machine_reg(cpu, UC_X86_REG_ESI) == run->entry);
    ++run->called;
    machine_set(cpu, UC_X86_REG_ESI, OLD_HANDLER);
    machine_set(cpu, UC_X86_REG_EFLAGS, (machine_reg(cpu, UC_X86_REG_EFLAGS) & ~1u) | (uint32_t)run->failure);
    machine_set(cpu, UC_X86_REG_EIP, ip + 4);
}

static void print_points(const trace_run *run, int interruptible)
{
    size_t index;
    const char *separator = "";
    putchar('[');
    for (index = 0; index < run->count; ++index) {
        if (run->trace[index].interruptible != interruptible) continue;
        printf("%s\"0x%x\"", separator, run->trace[index].address);
        separator = ", ";
    }
    putchar(']');
}

void run_ios(machine_bytes payload)
{
    static const uint8_t unsupported[] = {0xe8,0x2e,0x30,0,0,0x90,0x90,0x90,0x90};
    uint32_t symbols[SYMBOLS];
    trace_run baseline = {0};
    size_t index;
    int fail;
    uc_engine *cpu;
    uc_hook hook;
    CHECK(payload.size >= sizeof(symbols) && payload.size < OLD_HANDLER - ARTIFACT);
    memcpy(symbols, payload.data + payload.size - sizeof(symbols), sizeof(symbols));
    cpu = fresh(payload, symbols);
    UC(uc_hook_add(cpu, &hook, UC_HOOK_CODE, (void *)(uintptr_t)trace_instruction, &baseline, 1, 0));
    UC(uc_emu_start(cpu, symbols[ENTRY], OLD_HANDLER + 1, 1000000, 200));
    CHECK(baseline.reached && baseline.count);
    CHECK(machine_get(cpu, symbols[CALLS]) == 1 && machine_get(cpu, DOS_CACHE) == symbols[TABLE]);
    UC(uc_close(cpu));

    for (index = 0; index < baseline.count; ++index) {
        nested_run run = {0};
        if (!baseline.trace[index].interruptible) continue;
        run.point = baseline.trace[index].address;
        run.entry = symbols[ENTRY];
        cpu = fresh(payload, symbols);
        UC(uc_hook_add(cpu, &hook, UC_HOOK_CODE, (void *)(uintptr_t)nested_instruction, &run, 1, 0));
        UC(uc_emu_start(cpu, symbols[ENTRY], OLD_HANDLER + 1, 1000000, 500));
        CHECK(run.started && !run.nested && run.reached);
        CHECK(machine_get(cpu, symbols[CALLS]) == 1 && machine_get(cpu, DOS_CACHE) == symbols[TABLE]);
        CHECK(machine_get(cpu, symbols[TABLE_SEEN]) == 0xdeadbeef);
        CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 0x2a && machine_reg(cpu, UC_X86_REG_ESI) == HANDLER &&
            machine_reg(cpu, UC_X86_REG_EFLAGS) == 0x202);
        UC(uc_close(cpu));
    }

    cpu = fresh(payload, symbols);
    machine_put(cpu, symbols[CALLS], 1);
    UC(uc_mem_unmap(cpu, 0x120000, 0x10000));
    UC(uc_emu_start(cpu, symbols[ENTRY], OLD_HANDLER, 1000000, 100));
    CHECK(machine_reg(cpu, UC_X86_REG_EIP) == OLD_HANDLER);
    CHECK(machine_get(cpu, symbols[CALLS]) == 1);
    UC(uc_close(cpu));

    cpu = fresh(payload, symbols);
    UC(uc_mem_write(cpu, RETURN - 0x88b, unsupported, sizeof(unsupported)));
    UC(uc_emu_start(cpu, symbols[ENTRY], OLD_HANDLER, 1000000, 150));
    CHECK(machine_reg(cpu, UC_X86_REG_EIP) == OLD_HANDLER);
    CHECK(machine_get(cpu, symbols[CALLS]) == 0 && machine_get(cpu, DOS_CACHE) == 0xdeadbeef);
    UC(uc_close(cpu));

    for (fail = 0; fail < 2; ++fail) {
        install_run run = {symbols[ENTRY], fail, 0};
        cpu = fresh(payload, symbols);
        machine_put(cpu, symbols[PREVIOUS], 0);
        machine_put(cpu, STACK, STOP);
        machine_set(cpu, UC_X86_REG_EAX, 0);
        UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)install_service, &run, 1, 0));
        UC(uc_emu_start(cpu, symbols[CONTROL], STOP, 1000000, 100));
        CHECK(run.called == 1 && machine_reg(cpu, UC_X86_REG_EIP) == STOP);
        CHECK((machine_reg(cpu, UC_X86_REG_EFLAGS) & 1u) == (uint32_t)fail);
        CHECK(machine_get(cpu, symbols[PREVIOUS]) == (fail ? 0u : (uint32_t)OLD_HANDLER));
        CHECK(machine_get(cpu, DOS_CACHE) == 0xdeadbeef);
        UC(uc_close(cpu));
    }
    fputs("{\"result\":\"pass\",\"scope\":\"authored machine instructions with synthetic nested entries; not proof of Windows interrupt scheduling\","
        "\"nested_entry_instruction_points\":", stdout);
    print_points(&baseline, 1);
    fputs(",\"interrupt_disabled_instruction_points\":", stdout);
    print_points(&baseline, 0);
    puts(",\"discarded_icode_after_one_shot\":\"pass\",\"hook_install\":[{\"failed\":false,\"carry\":false},"
        "{\"failed\":true,\"carry\":true}],\"patched_query_rejected\":true}");
}
