#include "machine.h"
#include <stddef.h>
#include "../../../../../src/addon/win9x-drv/w9xlfn/dll/request.h"

_Static_assert(offsetof(LFN_REQUEST, size) == 0, "wire offset size");
_Static_assert(offsetof(LFN_REQUEST, version) == 2, "wire offset version");
_Static_assert(offsetof(LFN_REQUEST, operation) == 4, "wire offset operation");
_Static_assert(offsetof(LFN_REQUEST, mode) == 6, "wire offset mode");
_Static_assert(offsetof(LFN_REQUEST, attributes) == 8, "wire offset attributes");
_Static_assert(offsetof(LFN_REQUEST, action) == 10, "wire offset action");
_Static_assert(offsetof(LFN_REQUEST, pdb) == 12, "wire offset pdb");
_Static_assert(offsetof(LFN_REQUEST, chars) == 16, "wire offset chars");
_Static_assert(offsetof(LFN_REQUEST, error) == 18, "wire offset error");
_Static_assert(offsetof(LFN_REQUEST, handle) == 20, "wire offset handle");
_Static_assert(offsetof(LFN_REQUEST, taken) == 22, "wire offset taken");
_Static_assert(offsetof(LFN_REQUEST, path) == 24, "wire offset path");
_Static_assert(offsetof(LFN_REQUEST, second_chars) == 544, "wire offset second_chars");
_Static_assert(offsetof(LFN_REQUEST, reserved) == 546, "wire offset reserved");
_Static_assert(offsetof(LFN_REQUEST, second_path) == 548, "wire offset second_path");
_Static_assert(offsetof(LFN_REQUEST, volume_flags) == 1068, "wire offset volume_flags");
_Static_assert(offsetof(LFN_REQUEST, maximum_component) == 1072, "wire offset maximum_component");
_Static_assert(offsetof(LFN_REQUEST, maximum_path) == 1076, "wire offset maximum_path");
_Static_assert(offsetof(LFN_REQUEST, filesystem) == 1080, "wire offset filesystem");
_Static_assert(offsetof(LFN_REQUEST, result) == 1112, "wire offset result");
_Static_assert(sizeof(LFN_REQUEST) == 1156 && sizeof(LFN_SPACE) == 44, "wire size");

enum { PREPARE, PATH_BUFFER, OPERATION, VOLUME_CAPACITY, EXEC_PM, PREVIOUS_PM, LAST_AX, LAST_CF, CONVERT_TIMES, ATTRIBUTE_OUTPUT, COPY_PATH, CLIENT_UNICODE, CLIENT_WRITE, CLIENT_BINARY, ENCODE_PATH, CONTROL, DIRECT21, LFN_MAP, IS_DIRECT, CLIENT_OFFSET, CLIENT_SELECTOR, CLASSIC_MAP, NEEDS_LFN, SEARCH_FAILED, REQUEST_ERROR, UNLOCK, DOS_ENTRY, V86_FILE, SYMBOLS };
enum { CLIENT = 0x40000, BUFFER = 0x41000, REQUEST = BUFFER + 1024, REQUEST_SIZE = sizeof(LFN_REQUEST),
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

typedef struct {
    uint32_t entry, v86;
    unsigned setup, returns, owner;
} direct_fixture;

static void direct_services(uc_engine *cpu, uint32_t vector, void *context)
{
    direct_fixture *f = context;
    uint32_t ip = machine_reg(cpu, UC_X86_REG_EIP);
    CHECK(vector == 0x20);
    switch (machine_get(cpu, ip)) {
    case 0x1000c:
        CHECK(f->setup == 0 && machine_reg(cpu, UC_X86_REG_ESI) == f->entry);
        machine_set(cpu, UC_X86_REG_EAX, 0x003b03a2);
        ++f->setup;
        break;
    case 0x10041:
        CHECK(f->setup == 1 && machine_reg(cpu, UC_X86_REG_EAX) == 0x21);
        CHECK(machine_reg(cpu, UC_X86_REG_ESI) == f->v86);
        ++f->setup;
        break;
    case 0x10044:
        CHECK(f->setup == 2 && machine_reg(cpu, UC_X86_REG_EAX) == 0x21);
        machine_set(cpu, UC_X86_REG_ECX, 0x3b);
        machine_set(cpu, UC_X86_REG_EDX, 0x3a6);
        ++f->setup;
        break;
    case 0x10045:
        CHECK(f->setup == 3 && machine_reg(cpu, UC_X86_REG_EAX) == 0x21);
        CHECK(machine_reg(cpu, UC_X86_REG_ECX) == 0x3b && machine_reg(cpu, UC_X86_REG_EDX) == 0x3a2);
        ++f->setup;
        break;
    case 0x10047:
        CHECK(!f->owner && !f->returns);
        machine_put(cpu, CLIENT + 0x2c, 0x202);
        ++f->returns;
        break;
    default:
        CHECK(f->returns == 1);
        owner_services(cpu, vector, &f->owner);
        return;
    }
    machine_set(cpu, UC_X86_REG_EIP, ip + 4);
}

typedef struct {
    uint16_t interrupt, function, handle, cx, si;
    int selected;
} route;
static const route variants[] = {
    {0x20, 0x716c, 0, 0, 0, 0}, {0x21, 0x7100, 0, 0, 0, 0},
    {0x21, 0x716c, 0, 0, 0, 1}, {0x21, 0x7160, 0, 3, 0, 0},
    {0x21, 0x7160, 0, 0x8002, 0, 1}, {0x21, 0x714e, 0, 0x16, 1, 1}, {0x21, 0x714e, 0, 0x16, 2, 0},
    {0x21, 0x714e, 0, 0x06, 0, 1}, {0x21, 0x714e, 0, 0x0808, 0, 1}, {0x21, 0x714e, 0, 0x16, 0, 1},
    {0x21, 0x714f, 0x4001, 0, 1, 1}, {0x21, 0x714f, 0x4001, 0, 2, 0}, {0x21, 0x714f, 1, 0, 0, 0},
    {0x21, 0x714f, 0x4001, 0, 0, 1}, {0x21, 0x71a1, 1, 0, 0, 0},
    {0x21, 0x71a1, 0x4001, 0, 0, 1},
    {0x21, 0x7143, 0, 0, 0, 1}, {0x21, 0x7143, 1, 0, 0, 1},
    {0x21, 0x7143, 2, 0, 0, 1}, {0x21, 0x7143, 3, 0, 0, 1},
    {0x21, 0x7143, 4, 0, 0, 1}, {0x21, 0x7143, 5, 0, 0, 1},
    {0x21, 0x7143, 6, 0, 0, 1}, {0x21, 0x7143, 7, 0, 0, 1},
    {0x21, 0x7143, 8, 0, 0, 1}, {0x21, 0x7143, 0xffff, 0, 0, 0},
    {0x21, 0x71a8, 0, 0, 0, 1}, {0x21, 0x71aa, 0, 0, 0, 1},
    {0x21, 0x713b, 0, 0, 0, 1}, {0x21, 0x7147, 0, 0, 0, 1},
    {0x21, 0x7141, 0, 0, 0, 1}, {0x21, 0x7141, 0, 0, 1, 1},
    {0x21, 0x7141, 0, 0, 0xffff, 1},
    {0x21, 0x7139, 0, 0, 0, 1}, {0x21, 0x713a, 0, 0, 0, 1},
    {0x21, 0x7156, 0, 0, 0, 1}, {0x21, 0x71a0, 0, 0, 0, 1},
    {0x21, 0x7160, 0, 1, 0, 1}, {0x21, 0x7160, 0, 0x0101, 0, 0},
    {0x21, 0x7160, 0, 0x8000, 0, 1}, {0x21, 0x7160, 0, 0x8001, 0, 1},
    {0x21, 0x7160, 0, 2, 0, 1}, {0x21, 0x714f, 0x4001, 0, 2, 0},
    {0x21, 0x7160, 0, 0x8003, 0, 0}, {0x21, 0x7143, 9, 0, 0, 0},
    {0x21, 0x6900, 3, 0, 0, 1}, {0x21, 0x6901, 3, 0, 0, 0}
};

static route routes[sizeof(variants)/sizeof(route)+256];
static void verify_lfn_map(uc_engine *cpu, uint32_t table)
{
    static const uint8_t functions[] = {
        0x6c,0x39,0x3a,0x43,0x56,0xa0,0x60,0x4e,0x4f,0xa1,
        0, /* Internal drive/cwd callback. */
        0x41,0x3b,0x47,0xa8,0xaa
    };
    uint8_t expected[256]={0};
    memcpy(routes,variants,sizeof(variants));
    for(unsigned i=0;i<sizeof(functions);++i)
        if(functions[i])expected[functions[i]]=(uint8_t)(i+1);
    machine_equal(cpu,table,expected,sizeof(expected));
    for(unsigned i=0;i<256;++i) {
        route *r=&routes[sizeof(variants)/sizeof(route)+i];
        r->interrupt=0x21;
        r->function=(uint16_t)(0x7100+i);
        r->handle=(i==0x4f || i==0xa1)?0x4001:0;
        r->selected=expected[i]!=0;
    }
}

static void verify_classic_paths(uc_engine *cpu, const uint32_t *offsets)
{
    static const uint8_t routes16[256] = {
        [0x39]=2,[0x3a]=3,[0x3b]=13,[0x3c]=1,[0x3d]=1,[0x41]=12,[0x43]=4,
        [0x4e]=18,[0x56]=5,[0x5a]=18,[0x5b]=1,[0x60]=18,[0x6c]=1
    };
    static const struct { const char *name; unsigned need; } names[] = {
        {"C:\\DOS\\*.INF",0},{"..\\a\\12345678.txt",0},{"A:.",0},
        {"X:\\REPOS~1.HO~\\V7VGA-~1\\MSDISP.INF",0},{"C:\\CON",0},
        {"O:\\repos.hobby\\MSDISP.INF",1},{"a/b/v7vga-winme/*.INF",1},
        {"O:\\repos.hob\\short name",1},{"..\\test.a.b",1},{".hidden",1},
        {"foo+bar",1},{"path\\file=1",1},{"longname9",1},{"..\\x.1234",1}
    };
    machine_equal(cpu,offsets[CLASSIC_MAP],routes16,sizeof(routes16));
    for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i) {
        uint16_t wide[260]={0};
        for(unsigned j=0;names[i].name[j];++j)wide[j]=(uint8_t)names[i].name[j];
        UC(uc_mem_write(cpu,BUFFER,wide,sizeof(wide)));
        machine_set(cpu,UC_X86_REG_ESI,BUFFER);
        machine_call32(cpu,offsets[NEEDS_LFN]);
        CHECK((machine_reg(cpu,UC_X86_REG_EFLAGS)&1)==names[i].need);
    }
    /* Four DBCS characters fit the base, a fifth must not be truncated. */
    for(unsigned length=4;length<=5;++length) {
        uint16_t wide[]={0x6587,0x6587,0x6587,0x6587,0x6587,0};
        wide[length]=0;
        UC(uc_mem_write(cpu,BUFFER,wide,sizeof(wide)));
        machine_set(cpu,UC_X86_REG_ESI,BUFFER);
        machine_call32(cpu,offsets[NEEDS_LFN]);
        CHECK((machine_reg(cpu,UC_X86_REG_EFLAGS)&1)==(length==5 ? 1u : 0u));
    }
}

static void verify_direct(uc_engine *cpu, const uint32_t *offsets)
{
    static const struct { uint16_t flags, ax, action, selected; } cases[] = {
        {0x1062, 0x716c, 0x12, 1}, {0x1062, 0x716c, 1, 1},
        {0x1162, 0x716c, 1, 0}, {0x10e2, 0x716c, 1, 0}, {0x1062, 0x3d00, 1, 0}
    };
    direct_fixture f = { offsets[DIRECT21], offsets[V86_FILE], 0, 0, 0 };
    machine_put(cpu, offsets[DOS_ENTRY], 1);
    uc_hook hook;
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)direct_services, &f, 1, 0));
    for (unsigned i = 0; i < 3; ++i) {
        machine_set(cpu, UC_X86_REG_EAX, i ? 3 : 2);
        machine_call32(cpu, offsets[CONTROL]);
    }
    CHECK(f.setup == 4);
    const unsigned extra = sizeof(cases) / sizeof(cases[0]);
    for (unsigned i = 0; i < extra + sizeof(routes) / sizeof(routes[0]); ++i) {
        const unsigned r = i < extra ? 0 : i - extra;
        if (i >= extra && routes[r].interrupt != 0x21) continue;
        const uint16_t ax = i < extra ? cases[i].ax : routes[r].function;
        const unsigned selected = i < extra ? cases[i].selected :
            ((ax >> 8) == 0x71 && routes[r].selected);
        machine_put_word(cpu, CLIENT + 4, routes[r].si);
        machine_put_word(cpu, CLIENT + 0x10, routes[r].handle);
        machine_put_word(cpu, CLIENT + 0x18, routes[r].cx);
        f.returns = f.owner = 0;
        machine_set(cpu, UC_X86_REG_EBP, CLIENT);
        machine_set(cpu, UC_X86_REG_EBX, BUFFER);
        machine_put(cpu, BUFFER, i < extra ? cases[i].flags : 0x1062);
        machine_put_word(cpu, CLIENT + 0x14, i < extra ? cases[i].action : 0);
        machine_put_word(cpu, CLIENT + 0x1c, ax);
        machine_put(cpu, CLIENT + 0x24, 0x3a2);
        machine_put_word(cpu, CLIENT + 0x28, 0x3b);
        machine_put(cpu, CLIENT + 0x2c, 0x246);
        machine_call32(cpu, offsets[DIRECT21]);
        CHECK(f.returns == selected && f.owner == 3u * selected);
        if(selected)CHECK(!(machine_reg(cpu,UC_X86_REG_EFLAGS)&1));
        CHECK(machine_get(cpu, CLIENT + 0x24) == (selected ? 0x3a2u : 0x3a6u));
        CHECK(machine_word(cpu, CLIENT + 0x28) == 0x3b);
        CHECK(machine_word(cpu, CLIENT + 0x1c) == (selected ? 5 : ax));
        CHECK(machine_get(cpu, CLIENT + 0x2c) == (selected ? 0x203u : 0x246u));
    }
    UC(uc_hook_del(cpu, hook));
}

static void verify_routes(uc_engine *cpu, const uint32_t *offsets)
{
    static const uint8_t prior[] = { 0xb8, 0x7b, 0, 0, 0, 0xc3 }; /* mov eax,123; ret */
    unsigned calls = 0;
    uc_hook hook;
    machine_put(cpu, offsets[PREVIOUS_PM], PRIOR_HANDLER);
    UC(uc_mem_write(cpu, PRIOR_HANDLER, prior, sizeof(prior)));
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)owner_services, &calls, 1, 0));
    for (unsigned i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i) {
        calls = 0;
        machine_set(cpu, UC_X86_REG_EAX, routes[i].interrupt);
        machine_put_word(cpu, CLIENT + 4, routes[i].si);
        machine_put_word(cpu, CLIENT + 0x10, routes[i].handle);
        machine_put_word(cpu, CLIENT + 0x18, routes[i].cx);
        machine_put_word(cpu, CLIENT + 0x1c, routes[i].function);
        machine_put(cpu, CLIENT + 0x2c, 0x202);
        machine_put_word(cpu, OWNER_THREAD + 0x34, 0x9876);
        machine_call32(cpu, offsets[EXEC_PM]);
        CHECK(calls == (routes[i].selected ? 3u : 0u));
        if(routes[i].selected)CHECK(!(machine_reg(cpu,UC_X86_REG_EFLAGS)&1));
        CHECK(machine_reg(cpu, UC_X86_REG_EAX) == (routes[i].selected ? 0x21u : 123u));
        CHECK(machine_word(cpu, CLIENT + 0x1c) == (routes[i].selected ? 5 : routes[i].function));
        CHECK(machine_get(cpu, CLIENT + 0x2c) == (routes[i].selected ? 0x203u : 0x202u));
        CHECK(machine_word(cpu, OWNER_THREAD + 0x34) == (routes[i].selected ? 5 : 0x9876));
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
        machine_set(cpu, UC_X86_REG_EAX, f->scenario == 2 && selector == 0x23 ? 0x7210 : 0xffff);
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
        const uint32_t full = scenario == 2 ? 0x7200 : 0x63fff0;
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
        CHECK(machine_get(cpu,offsets[CLIENT_OFFSET])==address);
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

/* SI=1 must retain the original DEM packed dates byte for byte and must
 * not enter the guest FILETIME conversion service. */
typedef struct {
    unsigned phase, conversions, fail;
    uint8_t frame[108];
} time_fixture;

static void time_services(uc_engine *cpu, uint32_t vector, void *context)
{
    time_fixture *f=context;
    const uint32_t ip=machine_reg(cpu,UC_X86_REG_EIP);
    CHECK(vector==0x20);
    switch(machine_get(cpu,ip)) {
    case 0x1008d:
        CHECK(!f->phase);
        UC(uc_mem_write(cpu,machine_reg(cpu,UC_X86_REG_EDI),f->frame,sizeof(f->frame)));
        f->phase=1;
        break;
    case 0x10083:
        CHECK(f->phase==1);
        f->phase=2;
        break;
    case 0x1004c:
        CHECK(f->phase==2 && machine_reg(cpu,UC_X86_REG_ECX)==0x3b);
        CHECK(machine_reg(cpu,UC_X86_REG_EDX)==0x3a6);
        f->phase=3;
        break;
    case 0x10085:
        CHECK(f->phase==3);
        CHECK(machine_word(cpu,CLIENT+0x1c)==0x71a7 && machine_word(cpu,CLIENT+0x10)==1);
        CHECK(machine_word(cpu,CLIENT+0x38)==0x47 && machine_get(cpu,CLIENT)==0x204+8*f->conversions);
        CHECK(machine_word(cpu,CLIENT+0x14)==0x5821 && machine_word(cpu,CLIENT+0x18)==0x1234+f->conversions);
        ++f->conversions;
        machine_put(cpu,CLIENT+0x2c,f->fail==f->conversions);
        machine_put_word(cpu,CLIENT+0x1c,87);
        f->phase=4;
        break;
    case 0x10086:
        CHECK(f->phase==4);
        f->phase=1;
        break;
    case 0x1008e:
        CHECK(f->phase==1);
        machine_equal(cpu,machine_reg(cpu,UC_X86_REG_ESI),f->frame,sizeof(f->frame));
        UC(uc_mem_write(cpu,CLIENT,f->frame,sizeof(f->frame)));
        f->phase=5;
        break;
    default: CHECK(0);
    }
    machine_set(cpu,UC_X86_REG_EIP,ip+4);
}

static void verify_direct_find_times(uc_engine *cpu, const uint32_t *offsets)
{
    time_fixture f={0};
    uc_hook hook;
    UC(uc_hook_add(cpu,&hook,UC_HOOK_INTR,(void *)(uintptr_t)time_services,&f,1,0));
    machine_set(cpu,UC_X86_REG_EBP,CLIENT);
    machine_put(cpu,offsets[IS_DIRECT],1);
    machine_put(cpu,offsets[CLIENT_OFFSET],0x200);
    machine_put_word(cpu,offsets[CLIENT_SELECTOR],0x47);
    for(unsigned i=0;i<3;++i)machine_put(cpu,BUFFER+4+8*i,0x58211234+i);
    machine_put_word(cpu,CLIENT+4,0);
    UC(uc_mem_read(cpu,CLIENT,f.frame,sizeof(f.frame)));
    for(f.fail=0;f.fail<=3;++f.fail) {
        f.phase=f.conversions=0;
        machine_call32(cpu,offsets[CONVERT_TIMES]);
        CHECK(f.phase==5 && f.conversions==(f.fail?f.fail:3));
        CHECK((machine_reg(cpu,UC_X86_REG_EFLAGS)&1)==(f.fail?1u:0u));
        CHECK(machine_reg(cpu,UC_X86_REG_EAX)==(f.fail?87u:0u));
        machine_equal(cpu,CLIENT,f.frame,sizeof(f.frame));
    }
    machine_put(cpu,offsets[IS_DIRECT],0);
    UC(uc_hook_del(cpu,hook));
}

static void verify_packed_find_times(uc_engine *cpu, const uint32_t *offsets)
{
    uint8_t frame[108], data[318];
    for (unsigned i=0; i<sizeof(data); ++i) data[i]=(uint8_t)(i*31+7);
    memset(frame,0xa5,sizeof(frame));
    frame[4]=1;frame[5]=0;
    UC(uc_mem_write(cpu,CLIENT,frame,sizeof(frame)));
    UC(uc_mem_write(cpu,BUFFER,data,sizeof(data)));
    machine_set(cpu,UC_X86_REG_EBP,CLIENT);
    machine_set(cpu,UC_X86_REG_EFLAGS,0x203);
    machine_call32(cpu,offsets[CONVERT_TIMES]);
    CHECK(!(machine_reg(cpu,UC_X86_REG_EFLAGS)&1));
    machine_equal(cpu,CLIENT,frame,sizeof(frame));
    machine_equal(cpu,BUFFER,data,sizeof(data));
}

static void verify_attribute_output(uc_engine *cpu, const uint32_t *offsets)
{
    uint8_t frame[108],expected[108];
    const uint16_t date=0x1f88,time=0x4e41,hundredths=123;
    for(unsigned mode=0;mode<=8;++mode) {
        memset(frame,0xa5,sizeof(frame));memcpy(expected,frame,sizeof(frame));
        machine_put_word(cpu,REQUEST+6,(uint16_t)mode);
        machine_put_word(cpu,REQUEST+1112,date);
        machine_put_word(cpu,REQUEST+1114,time);
        machine_put_word(cpu,REQUEST+1116,hundredths);
        if(mode==2)memcpy(expected+0x14,&time,2);
        if(mode>=4 && !(mode&1)) {
            memcpy(expected,&date,2);memcpy(expected+0x18,&time,2);
            memcpy(expected+4,&hundredths,2);
        }
        UC(uc_mem_write(cpu,CLIENT,frame,sizeof(frame)));
        machine_set(cpu,UC_X86_REG_EBP,CLIENT);
        machine_call32(cpu,offsets[ATTRIBUTE_OUTPUT]);
        machine_equal(cpu,CLIENT,expected,sizeof(frame));
    }
}

static void copy_services(uc_engine *cpu,uint32_t vector,void *context)
{
    unsigned *counts=context;
    uint32_t ip=machine_reg(cpu,UC_X86_REG_EIP),sp=machine_reg(cpu,UC_X86_REG_ESP);
    CHECK(vector==0x20);
    switch(machine_get(cpu,ip)) {
    case 0x10134:
        machine_put(cpu,machine_get(cpu,sp+4)+16,0x1000);
        machine_put(cpu,machine_get(cpu,sp+4)+20,4);
        machine_set(cpu,UC_X86_REG_EAX,28);break;
    case 0x10067: machine_set(cpu,UC_X86_REG_EAX,1);break;
    case 0x10063: ++counts[0];machine_set(cpu,UC_X86_REG_EAX,1);break;
    case 0x10064: ++counts[1];break;
    default: CHECK(0);
    }
    machine_set(cpu,UC_X86_REG_EIP,ip+4);
}
static void verify_unicode_short_input(uc_engine *cpu,const uint32_t *offsets)
{
    const uint8_t input[]={0x41,0,0x2d,0x4e,0,0};
    uint8_t before[16];
    unsigned counts[2]={0};
    uc_hook hook;
    UC(uc_hook_add(cpu,&hook,UC_HOOK_INTR,(void *)(uintptr_t)copy_services,counts,1,0));
    for(unsigned i=0;i<2;++i) {
        const uint32_t source=i?0x50fff:0x50000;
        memset(before,0xa5,sizeof(before));
        UC(uc_mem_write(cpu,source,input,sizeof(input)));
        UC(uc_mem_write(cpu,BUFFER,before,sizeof(before)));
        machine_put(cpu,offsets[CLIENT_UNICODE],1);
        machine_put(cpu,offsets[CLIENT_WRITE],0);
        machine_put(cpu,offsets[CLIENT_BINARY],0);
        machine_set(cpu,UC_X86_REG_ESI,source);
        machine_set(cpu,UC_X86_REG_EDI,BUFFER);
        machine_set(cpu,UC_X86_REG_ECX,520);
        machine_call32(cpu,offsets[COPY_PATH]);
        CHECK(!(machine_reg(cpu,UC_X86_REG_EFLAGS)&1) && counts[0]==counts[1]);
        machine_equal(cpu,BUFFER,input,sizeof(input));
        machine_equal(cpu,BUFFER+sizeof(input),before,sizeof(before)-sizeof(input));
        machine_put(cpu,offsets[OPERATION],15);
        machine_put_word(cpu,CLIENT+0x14,0x22);
        machine_set(cpu,UC_X86_REG_EBP,CLIENT);
        machine_call32(cpu,offsets[ENCODE_PATH]);
        CHECK(!(machine_reg(cpu,UC_X86_REG_EFLAGS)&1));
        CHECK(machine_word(cpu,BUFFER+1040)==2);
        machine_equal(cpu,BUFFER+1048,input,sizeof(input));
    }
    /* A descriptor ending inside the UTF16 terminator must fail, not overread. */
    machine_set(cpu,UC_X86_REG_ESI,0x50000);
    machine_set(cpu,UC_X86_REG_EDI,BUFFER);
    machine_set(cpu,UC_X86_REG_ECX,5);
    machine_call32(cpu,offsets[COPY_PATH]);
    CHECK((machine_reg(cpu,UC_X86_REG_EFLAGS)&1) && counts[0]==counts[1]);
    machine_put(cpu,offsets[CLIENT_UNICODE],0);
    UC(uc_hook_del(cpu,hook));
}

typedef struct {
    unsigned calls, released;
    uint32_t direct;
} completion_trace;

static void completion_service(uc_engine *cpu, uint32_t vector, void *context)
{
    completion_trace *t = context;
    uint32_t ip = machine_reg(cpu, UC_X86_REG_EIP);
    static const uint32_t nested[] = {0x1008d, 0x10082, 0x1004c, 0x10085, 0x10086, 0x1008e};
    CHECK(vector == 0x20);
    if (machine_get(cpu, ip) == 0x1012f) {
        CHECK(++t->released == 1);
        /* Simulate immediate reuse by a different client on mutex release. */
        machine_put(cpu, t->direct, machine_get(cpu, t->direct) == 2 ? 0 : 2);
    } else {
        CHECK(t->calls < _countof(nested) && machine_get(cpu, ip) == nested[t->calls]);
        ++t->calls;
    }
    machine_set(cpu, UC_X86_REG_EIP, ip + 4);
}

static void verify_completion(uc_engine *cpu, const uint32_t *symbols)
{
    completion_trace t = {0, 0, symbols[IS_DIRECT]};
    uc_hook hook;
    const uint32_t stack = 0xe0000, stop = 0xf0000;
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)completion_service, &t, 1, 0));
    for (unsigned op = 8; op <= 9; ++op) {
        t.calls = 0;
        machine_put(cpu, symbols[OPERATION], op);
        machine_put(cpu, symbols[PATH_BUFFER], BUFFER);
        machine_put(cpu, REQUEST + 4, op);
        machine_put_word(cpu, REQUEST + 20, 0x4012);
        machine_set(cpu, UC_X86_REG_ESP, stack);
        machine_set(cpu, UC_X86_REG_EBP, CLIENT);
        machine_set(cpu, UC_X86_REG_EAX, 87);
        UC(uc_emu_start(cpu, symbols[SEARCH_FAILED], symbols[REQUEST_ERROR], 1000000, 200));
        CHECK(machine_reg(cpu, UC_X86_REG_EIP) == symbols[REQUEST_ERROR]);
        CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 87 && machine_reg(cpu, UC_X86_REG_ESP) == stack);
        CHECK(t.calls == (op == 8 ? 6u : 0u));
        CHECK(machine_get(cpu, REQUEST + 4) == (op == 8 ? 0x4012000au : 9u));
    }
    for (unsigned direct = 0; direct <= 2; ++direct) {
        t.released = 0;
        machine_put(cpu, symbols[IS_DIRECT], direct);
        machine_put(cpu, CLIENT + 0x24, 0x12345678);
        machine_put(cpu, stack + 8, CLIENT);
        machine_put(cpu, stack + 32, 0x247);
        machine_put(cpu, stack + 36, stop);
        machine_set(cpu, UC_X86_REG_ESP, stack);
        UC(uc_emu_start(cpu, symbols[UNLOCK], stop, 1000000, 100));
        CHECK(t.released == 1 && machine_reg(cpu, UC_X86_REG_EIP) == stop);
        CHECK(machine_reg(cpu, UC_X86_REG_ESP) == stack + 40);
        CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) == 0x247);
        CHECK((machine_get(cpu, CLIENT + 0x24) == 0x12345678) == (direct != 2));
    }
    UC(uc_hook_del(cpu, hook));
}

void run_lfncmp(machine_bytes payload)
{
    static const struct { uint16_t operation, mode, action; } cases[] = {
        { 1, 0xab21, 0x3412 }, { 2, 0xab21, 0x3412 }, { 3, 0xab21, 0x3412 },
        { 5, 0xab21, 0x3412 }, { 6, 0xab21, 0x3412 },
        { 4, 0x0021, 0x3412 },
        { 7, 0x8003, 0x3412 },
        { 8, 0xab21, 1 }, { 9, 0xab21, 1 }, { 10, 0xab21, 1 },
        { 11, 0xab21, 1 }, { 17, 0xab21, 1 }, { 18, 0xab21, 1 },
        { 15, 0x34, 1 }, { 16, 0xab, 0x21 }, { 13, 0xab21, 1 }, { 14, 0x12, 1 },
        { 12, 0xab21, 0 }, { 12, 0xab21, 1 }, { 12, 0xab21, 0xffff }
    };
    uint32_t offsets[SYMBOLS];
    uc_engine *cpu = machine_open(UC_MODE_32, 0x800000);
    uint8_t input[REQUEST_SIZE + 1], expected[REQUEST_SIZE + 1];
    memcpy(offsets, machine_slice(payload, payload.size - sizeof(offsets), sizeof(offsets)), sizeof(offsets));
    CHECK(payload.size < 0x71ff); /* The 16-bit boundary fixture must not overwrite code. */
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
        const uint16_t header[] = { REQUEST_SIZE, LFN_VERSION, cases[i].operation, cases[i].mode, 0xef43, cases[i].action };
        UC(uc_mem_write(cpu, REQUEST, input, sizeof(input)));
        machine_put(cpu, offsets[OPERATION], cases[i].operation);
        machine_put_word(cpu, CLIENT + 4, cases[i].operation == 12 ? cases[i].action : 0);
        machine_call32(cpu, offsets[PREPARE]);
        CHECK(machine_reg(cpu, UC_X86_REG_EDI) == REQUEST);
        CHECK(machine_get(cpu, offsets[VOLUME_CAPACITY]) == 0xef43);
        memset(expected, 0, sizeof(expected));
        memcpy(expected, header, sizeof(header));
        if(cases[i].operation==4)memcpy(expected+1114,&header[4],2);
        expected[REQUEST_SIZE] = 0xa5;
        machine_equal(cpu, REQUEST, expected, sizeof(expected));
    }
    verify_media(cpu, offsets);
    verify_lfn_map(cpu, offsets[LFN_MAP]);
    verify_classic_paths(cpu, offsets);
    verify_routes(cpu, offsets);
    verify_write_pages(cpu, offsets);
    verify_packed_find_times(cpu, offsets);
    verify_attribute_output(cpu, offsets);
    verify_unicode_short_input(cpu, offsets);
    verify_direct(cpu, offsets);
    verify_direct_find_times(cpu, offsets);
    verify_completion(cpu, offsets);
    UC(uc_close(cpu));
    puts("PASS LFNCMP95 request ABI, INT 21 routing, volume buffer and write source pages");
}
