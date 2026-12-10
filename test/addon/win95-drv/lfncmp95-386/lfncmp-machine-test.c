#include "machine.h"

enum { PREPARE, PATH_BUFFER, OPERATION, VOLUME_CAPACITY, EXEC_PM, PREVIOUS_PM, LAST_AX, LAST_CF, SYMBOLS };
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
        {0x21, 0x71a1, 0x4001, 0, 0, 1},
        {0x21, 0x7141, 0, 0, 0, 1}, {0x21, 0x7141, 0, 0, 1, 0},
        {0x21, 0x7141, 0, 0, 0xffff, 0},
        {0x21, 0x6900, 3, 0, 0, 1}, {0x21, 0x6901, 3, 0, 0, 0}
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
    UC(uc_hook_del(cpu, hook));
}

typedef struct {
    unsigned scenario, calls, acquired, released, locks, unlocks;
    uint8_t saved[108];
} media_fixture;

static void media_services(uc_engine *cpu, uint32_t vector, void *context)
{
    media_fixture *f = context;
    uint32_t ip = machine_reg(cpu, UC_X86_REG_EIP), sp = machine_reg(cpu, UC_X86_REG_ESP);
    uint32_t service = machine_get(cpu, ip), selector, pointer;
    CHECK(vector == 0x20);
    switch (service) {
    case 0x10103: machine_set(cpu, UC_X86_REG_EAX, 0); break;
    case 0x1012e: ++f->acquired; break;
    case 0x1012f: ++f->released; break;
    case 0x10108: machine_set(cpu, UC_X86_REG_EDI, OWNER_THREAD); break;
    case 0x10001: machine_set(cpu, UC_X86_REG_EBX, 0x45000); break;
    case 0x1007b:
        selector = machine_get(cpu, sp);
        CHECK(selector == 0x1b || selector == 0x23);
        machine_set(cpu, UC_X86_REG_EAX, f->scenario == 2 && selector == 0x23 ? 0x1210 : 0xffff);
        machine_set(cpu, UC_X86_REG_EDX, selector == 0x1b ? (f->scenario == 5 ? 0x00bffb00 : 0x00cffb00) :
            f->scenario == 2 ? 0x0040f300 : 0x00cff300);
        break;
    case 0x1006e: machine_set(cpu, UC_X86_REG_EAX, 0); break;
    case 0x10134:
        pointer = machine_get(cpu, sp + 4);
        machine_put(cpu, pointer + 16, 0x1000);
        machine_put(cpu, pointer + 20, f->scenario == 3 || (f->scenario == 6 && f->calls) ? 1 : 4);
        machine_set(cpu, UC_X86_REG_EAX, 28);
        break;
    case 0x10067: machine_set(cpu, UC_X86_REG_EAX, 1); break;
    case 0x10063: ++f->locks; machine_set(cpu, UC_X86_REG_EAX, 1); break;
    case 0x10064: ++f->unlocks; break;
    case 0x1008d:
        UC(uc_mem_read(cpu, CLIENT, f->saved, sizeof(f->saved)));
        UC(uc_mem_write(cpu, machine_reg(cpu, UC_X86_REG_EDI), f->saved, sizeof(f->saved)));
        break;
    case 0x1008e:
        machine_equal(cpu, machine_reg(cpu, UC_X86_REG_ESI), f->saved, sizeof(f->saved));
        UC(uc_mem_write(cpu, CLIENT, f->saved, sizeof(f->saved)));
        break;
    case 0x10082: case 0x10086: break;
    case 0x10084:
        CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 0x21);
        CHECK(machine_word(cpu, CLIENT + 0x1c) == 0x6900);
        CHECK(machine_word(cpu, CLIENT + 0x10) == 3);
        CHECK(machine_word(cpu, CLIENT + 0x3c) * 16u + machine_get(cpu, CLIENT + 0x14) == BUFFER);
        CHECK(machine_word(cpu, BUFFER) == 0);
        ++f->calls;
        machine_put_word(cpu, CLIENT + 0x1c, f->scenario == 1 ? 15 : 0);
        machine_put(cpu, CLIENT + 0x2c, f->scenario == 1 ? 1 : 0);
        if (f->scenario != 1) {
            uint8_t output[25] = {0};
            for (unsigned i = 2; i < sizeof(output); ++i) output[i] = (uint8_t)(0x40 + i);
            UC(uc_mem_write(cpu, BUFFER, output, sizeof(output)));
        }
        break;
    default:
        fprintf(stderr, "Unexpected media service %08x\n", service);
        exit(1);
    }
    machine_set(cpu, UC_X86_REG_EIP, ip + 4);
}

static void verify_media(uc_engine *cpu, const uint32_t *offsets)
{
    media_fixture f;
    uc_hook hook;
    static const uint8_t prior[] = {0xb8, 0x7b, 0, 0, 0, 0xc3};
    UC(uc_mem_write(cpu, PRIOR_HANDLER, prior, sizeof(prior)));
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)media_services, &f, 1, 0));
    for (unsigned scenario = 0; scenario < 7; ++scenario) {
        uint8_t before[27], expected[27], untouched[32];
        const uint32_t full = scenario == 2 ? 0x1200 : 0x63fff0;
        const uint32_t address = scenario == 5 ? full & 0xffff : full;
        const unsigned success = scenario == 0 || scenario == 5;
        const unsigned calls = success || scenario == 1 || scenario == 6;
        memset(&f, 0, sizeof(f)); f.scenario = scenario;
        memset(before, 0xa5, sizeof(before)); before[1] = scenario == 4 ? 1 : 0; before[2] = 0;
        memcpy(expected, before, sizeof(expected));
        if (success) for (unsigned i = 2; i < 25; ++i) expected[i + 1] = (uint8_t)(0x40 + i);
        memset(untouched, 0x5a, sizeof(untouched));
        UC(uc_mem_write(cpu, 0xf200, untouched, sizeof(untouched)));
        UC(uc_mem_write(cpu, address - 1, before, sizeof(before)));
        machine_put(cpu, offsets[PREVIOUS_PM], PRIOR_HANDLER);
        machine_set(cpu, UC_X86_REG_EBP, CLIENT);
        machine_set(cpu, UC_X86_REG_EAX, 0x21);
        machine_put_word(cpu, CLIENT + 0x28, 0x1b);
        machine_put_word(cpu, CLIENT + 0x3c, 0x23);
        machine_put(cpu, CLIENT + 0x14, full);
        machine_put_word(cpu, CLIENT + 0x10, 3);
        machine_put_word(cpu, CLIENT + 0x1c, 0x6900);
        machine_put(cpu, CLIENT + 0x2c, 0x202);
        machine_call32(cpu, offsets[EXEC_PM]);
        CHECK(f.calls == calls && f.acquired == 1 && f.released == 1 && f.locks == f.unlocks);
        CHECK(machine_word(cpu, CLIENT + 0x1c) == (success ? 0 : scenario == 1 ? 15 : 87));
        CHECK(machine_get(cpu, CLIENT + 0x2c) == (success ? 0x202u : 0x203u));
        CHECK(machine_word(cpu, offsets[LAST_AX]) == machine_word(cpu, CLIENT + 0x1c));
        CHECK(machine_get(cpu, offsets[LAST_CF]) == (success ? 0u : 1u));
        CHECK(machine_get(cpu, CLIENT + 0x14) == full && machine_word(cpu, CLIENT + 0x3c) == 0x23);
        CHECK(machine_word(cpu, CLIENT + 0x10) == 3);
        machine_equal(cpu, address - 1, expected, sizeof(expected));
        machine_equal(cpu, 0xf200, untouched, sizeof(untouched));
    }
    UC(uc_hook_del(cpu, hook));
}

enum write_case {
    WRITE_OK, WRITE_LOCK_FAILURE, WRITE_EMPTY, WRITE_EMPTY_REENTRY, WRITE_16BIT, WRITE_NOACCESS,
    WRITE_BAD_DESCRIPTOR, WRITE_REENTRY, WRITE_BAD_RANGE, WRITE_NESTED, WRITE_CASES
};
static unsigned locks, unlocks, entered, left, scenario, lock_depth;
static uint32_t lock_pages[2], lock_counts[2];

static void write_services(uc_engine *cpu, uint32_t vector, void *context)
{
    uint32_t ip = machine_reg(cpu, UC_X86_REG_EIP);
    uint32_t sp = machine_reg(cpu, UC_X86_REG_ESP);
    uint32_t service = machine_get(cpu, ip);
    (void)context;
    CHECK(vector == 0x20);
    switch (service) {
    case 0x10001: machine_set(cpu, UC_X86_REG_EBX, 0x45000); break;
    case 0x10103:
        machine_set(cpu, UC_X86_REG_EAX, scenario == WRITE_REENTRY || scenario == WRITE_EMPTY_REENTRY ? OWNER_THREAD : 0);
        break;
    case 0x10108: machine_set(cpu, UC_X86_REG_EDI, OWNER_THREAD); break;
    case 0x1012e: ++entered; break;
    case 0x1012f: ++left; break;
    case 0x1007b: {
        uint32_t descriptor = machine_get(cpu, sp) == 0x1b ? 0x00cffb00 : 0x00cff300;
        if (scenario == WRITE_16BIT) descriptor &= ~0x400000u;
        if (scenario == WRITE_BAD_DESCRIPTOR) descriptor = 0;
        machine_set(cpu, UC_X86_REG_EAX, 0xffff);
        machine_set(cpu, UC_X86_REG_EDX, descriptor);
        break;
    }
    case 0x1006e:
        machine_set(cpu, UC_X86_REG_EAX, scenario == WRITE_16BIT ? 0x50000 : 0);
        break;
    case 0x10134: {
        uint32_t info = machine_get(cpu, sp + 4);
        machine_put(cpu, info + 16, 0x1000);
        machine_put(cpu, info + 20, scenario == WRITE_NOACCESS ? 1 : 4);
        machine_set(cpu, UC_X86_REG_EAX, 28);
        break;
    }
    case 0x10067:
        machine_set(cpu, UC_X86_REG_EAX, scenario == WRITE_BAD_RANGE ? 0 : machine_get(cpu, sp + 4));
        break;
    case 0x10063:
        CHECK(left == entered); /* Paging may reenter after scratch is released. */
        CHECK(machine_get(cpu, sp) == (lock_depth ? 0x61u : 0x51u));
        CHECK(machine_get(cpu, sp + 4) == (lock_depth ? 3u : 2u));
        CHECK(machine_get(cpu, sp + 8) == 0 && lock_depth < 2);
        if (scenario != WRITE_LOCK_FAILURE) {
            lock_pages[lock_depth] = machine_get(cpu, sp);
            lock_counts[lock_depth++] = machine_get(cpu, sp + 4);
        }
        ++locks;
        machine_set(cpu, UC_X86_REG_EAX, scenario != WRITE_LOCK_FAILURE);
        break;
    case 0x10064:
        CHECK(lock_depth > 0);
        --lock_depth;
        CHECK(machine_get(cpu, sp) == lock_pages[lock_depth]);
        CHECK(machine_get(cpu, sp + 4) == lock_counts[lock_depth]);
        CHECK(machine_get(cpu, sp + 8) == 0);
        ++unlocks;
        machine_set(cpu, UC_X86_REG_EAX, 1);
        break;
    default: fprintf(stderr, "unexpected write service %x\n", service); exit(1);
    }
    machine_set(cpu, UC_X86_REG_EIP, ip + 4);
}

static void verify_write_pages(uc_engine *cpu, const uint32_t *offsets)
{
    const uint32_t entry = offsets[EXEC_PM];
    const uint8_t prior[] = { 0xb8, 0x7b, 0, 0, 0, 0xf9, 0xc3 }; /* eax=123, CF=1 */
    uc_hook hook;
    machine_put(cpu, offsets[PREVIOUS_PM], PRIOR_HANDLER);
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)write_services, NULL, 1, 0));
    for (scenario = 0; scenario < WRITE_CASES; ++scenario) {
        locks = unlocks = entered = left = lock_depth = 0;
        UC(uc_mem_write(cpu, PRIOR_HANDLER, prior, sizeof(prior)));
        UC(uc_ctl_remove_cache(cpu, PRIOR_HANDLER, PRIOR_HANDLER + 256));
        machine_put(cpu, 0x46000, 0);
        machine_put(cpu, 0x45000, 0x1842); /* Observed enhanced-mode VM flags. */
        machine_set(cpu, UC_X86_REG_EBP, CLIENT);
        machine_set(cpu, UC_X86_REG_EAX, 0x21);
        machine_put_word(cpu, CLIENT + 0x28, 0x1b);
        machine_put_word(cpu, CLIENT + 0x3c, 0x23);
        machine_put(cpu, CLIENT + 0x14, scenario == WRITE_16BIT ? 0xabcd1ff0 : 0x51ff0);
        machine_put(cpu, CLIENT + 0x18, scenario == WRITE_EMPTY || scenario == WRITE_EMPTY_REENTRY ? 0 :
            scenario == WRITE_16BIT ? 0xffff0020 : 32);
        machine_put_word(cpu, CLIENT + 0x1c, 0x4000);
        machine_put(cpu, CLIENT + 0x2c, 0);
        if (scenario == WRITE_NESTED) {
            /* The previous handler recursively calls the real entry once with
             * a separate client frame, then returns its own EAX and flags. */
            uint8_t nested[] = {
                0x83,0x3d,0,0x60,4,0,0, 0x75,0x1d,
                0xc7,5,0,0x60,4,0,1,0,0,0, 0x55,0xbd,0,0x70,4,0,
                0xb8,0x21,0,0,0, 0xba,0,0,0,0, 0xff,0xd2,0x5d,
                0xb8,0x7b,0,0,0, 0xf9,0xc3
            };
            uint8_t frame[0x50];
            memcpy(nested + 31, &entry, sizeof(entry));
            UC(uc_mem_write(cpu, PRIOR_HANDLER, nested, sizeof(nested)));
            UC(uc_ctl_remove_cache(cpu, PRIOR_HANDLER, PRIOR_HANDLER + 256));
            UC(uc_mem_read(cpu, CLIENT, frame, sizeof(frame)));
            UC(uc_mem_write(cpu, 0x47000, frame, sizeof(frame)));
            machine_put(cpu, 0x47014, 0x61ff0);
            machine_put(cpu, 0x47018, 0x1020);
        }
        machine_call32(cpu, entry);
        CHECK(entered == left && lock_depth == 0);
        if (scenario == WRITE_EMPTY || scenario == WRITE_EMPTY_REENTRY) CHECK(entered == 0);
        if (scenario == WRITE_OK || scenario == WRITE_EMPTY || scenario == WRITE_EMPTY_REENTRY ||
            scenario == WRITE_16BIT || scenario == WRITE_NESTED) {
            CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 123);
            CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1);
            CHECK(locks == (scenario == WRITE_EMPTY || scenario == WRITE_EMPTY_REENTRY ? 0u : scenario == WRITE_NESTED ? 2u : 1u));
            CHECK(unlocks == locks);
            CHECK(machine_word(cpu, CLIENT + 0x1c) == 0x4000);
        } else {
            unsigned error = scenario == WRITE_LOCK_FAILURE ? 8 : scenario == WRITE_REENTRY ? 5 : 87;
            CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 0x21);
            CHECK(machine_word(cpu, CLIENT + 0x1c) == error);
            CHECK(machine_get(cpu, CLIENT + 0x2c) & 1);
            CHECK(machine_word(cpu, OWNER_THREAD + 0x34) == error);
            CHECK(!unlocks && locks == (scenario == WRITE_LOCK_FAILURE ? 1u : 0u));
        }
    }
    UC(uc_hook_del(cpu, hook));
}

void run_lfncmp(machine_bytes payload)
{
    static const struct { uint16_t operation, mode, action; } cases[] = {
        { 1, 0xab21, 0x3412 },
        { 4, 0x0021, 0x3412 },
        { 7, 0x0043, 0x3412 },
        { 8, 0xab21, 1 },
        { 12, 0xab21, 0 }
    };
    uint32_t offsets[SYMBOLS];
    uc_engine *cpu = machine_open(UC_MODE_32, 0x800000);
    uint8_t input[REQUEST_SIZE + 1], expected[REQUEST_SIZE + 1];
    memcpy(offsets, machine_slice(payload, payload.size - sizeof(offsets), sizeof(offsets)), sizeof(offsets));
    CHECK(payload.size < CLIENT);
    for (unsigned i = 0; i < SYMBOLS; ++i) CHECK(offsets[i] + 4 <= payload.size);
    UC(uc_mem_write(cpu, 0, payload.data, payload.size));
    machine_put(cpu, offsets[PATH_BUFFER], BUFFER);
    machine_put_word(cpu, CLIENT + 4, 0);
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
    verify_media(cpu, offsets);
    verify_routes(cpu, offsets);
    verify_write_pages(cpu, offsets);
    UC(uc_close(cpu));
    puts("PASS LFNCMP95 request ABI, INT 21 routing, volume buffer and write source pages");
}
