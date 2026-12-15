#include "machine.h"

enum {
    REQUEST, IOS_PREPARE, K_COUNTER, K_RETURN, MULTIPLEX, READ_VECTOR, SWAP_VECTOR,
    INT19, LPT_STRATEGY, LPT_INTERRUPT, COM_INTERRUPT, KEYBOARD_ENTRY, COLLECT_RMD,
    INT13, A20_CALLBACK, RMD_READY, R_COUNT, R_HIMEM, STRATEGY_INTERRUPT, VERSIONS, VERSION_ENTRY, OLD21, STARTUP_ENTRY, OLD2F, AGENT_VERSION, LOGO_VALIDATE, LOGO_HEADER, XMS, XMS_ENTRY, ROOT_DISPATCH,
    PARSE_ROOT, PARSE_LOGO, ROOT_PATH, LOGO_PATH, LOGO_ENABLED, SYMBOLS
};
enum {
    GOOD, OPEN_LPT3, OPEN_COM2, WRONG_NAME, WRONG_ATTRIBUTE, WRONG_STRATEGY, CYCLE,
    MISSING_PREDECESSOR, DUPLICATE_IOS, DUPLICATE_COMPAT, UNBOUNDED_SFT, INVALID_ROOT, DUPLICATE_SETVER, BAD_CDEV, BAD_TABLE, BAD_ABI, BAD_XMS
};
enum { DRIVER = 0x20000, BIOS = 0x700, RETURN_IP = 0x30ff0, REQUEST_HEADER = 0x30100 };

typedef struct {
    unsigned scenario, key, nested;
} compat_fixture;

static void dos_lookup(uc_engine *cpu, uint32_t number, void *context)
{
    compat_fixture *fixture = context;
    uint32_t ax = machine_reg(cpu, UC_X86_REG_AX);
    uint32_t flags = machine_reg(cpu, UC_X86_REG_EFLAGS) & ~1u;
    if (number == 0x16) {
        CHECK((ax >> 8) == (fixture->key ? 0x10u : 0x11u));
        machine_set(cpu, UC_X86_REG_AX, fixture->key ? fixture->key : 0x1e61);
        if (fixture->nested) {
            fixture->nested = 0;
            machine_put_word(cpu, BIOS + 12, 3);
            UC(uc_emu_stop(cpu));
        }
        flags &= ~0x40u;
    } else if (number == 0x2f) {
        switch (ax) {
        case 0xe7a3:
            if (fixture->scenario == DUPLICATE_IOS) machine_set(cpu, UC_X86_REG_AX, 0x4956);
            break;
        case 0xe798:
            if (fixture->scenario == DUPLICATE_COMPAT) machine_set(cpu, UC_X86_REG_AX, 0);
            break;
        case 0x4310:
            machine_set(cpu, UC_X86_REG_ES, 0xf000);
            machine_set(cpu, UC_X86_REG_BX, 0x2000);
            break;
        case 0x1216:
            if (!machine_reg(cpu, UC_X86_REG_BX) || fixture->scenario == UNBOUNDED_SFT) {
                machine_set(cpu, UC_X86_REG_ES, 0x4000);
                machine_set(cpu, UC_X86_REG_DI, 0x200);
            } else flags |= 1u;
            break;
        default:
            CHECK(0);
        }
    } else {
        if (number == 0x21 && ax == 0x3d00) {
            /* No installed VMM in this fixture. Keep the bootstrap defaults. */
            machine_set(cpu, UC_X86_REG_AX, 2);
            machine_set(cpu, UC_X86_REG_EFLAGS, flags | 1u);
            return;
        }
        CHECK(number == 0x21 && ax == 0x5200);
        machine_set(cpu, UC_X86_REG_ES, 0x70);
        machine_set(cpu, UC_X86_REG_BX, 2);
    }
    machine_set(cpu, UC_X86_REG_EFLAGS, flags);
}

static void invoke(uc_engine *cpu, uint32_t entry, uint32_t stop, int interrupt_frame)
{
    static const uint16_t frame[] = {0xff0, 0x3000, 0x202};
    machine_set(cpu, UC_X86_REG_CS, 0x2000);
    machine_set(cpu, UC_X86_REG_SP, 0x8000);
    UC(uc_mem_write(cpu, 0x58000, frame, sizeof(frame)));
    UC(uc_emu_start(cpu, DRIVER + entry, stop, 1000000, 2000));
    if (16 * machine_reg(cpu, UC_X86_REG_CS) + machine_reg(cpu, UC_X86_REG_IP) != stop)
        fprintf(stderr, "entry=%x expected=%x got=%x:%x sp=%x\n", entry, stop, machine_reg(cpu, UC_X86_REG_CS), machine_reg(cpu, UC_X86_REG_IP), machine_reg(cpu, UC_X86_REG_SP));
    CHECK(16 * machine_reg(cpu, UC_X86_REG_CS) + machine_reg(cpu, UC_X86_REG_IP) == stop);
    if (stop == RETURN_IP) CHECK(machine_reg(cpu, UC_X86_REG_SP) == (uint32_t)(0x8000 + (interrupt_frame ? 6 : 4)));
}


/* Execute the published handler against a DOS predecessor, including its FLAGS. */
typedef struct { uint16_t selected; unsigned calls; } version_fixture;
static void version_dos(uc_engine *cpu, uint32_t number, void *context)
{
    version_fixture *f = context;
    uint32_t ax = machine_reg(cpu, UC_X86_REG_AX);
    uint32_t stack = 16 * machine_reg(cpu, UC_X86_REG_SS) + machine_reg(cpu, UC_X86_REG_SP);
    CHECK(number == 0xfe);
    ++f->calls;
    if (ax == 0x3306 || ax == 0x3305) {
        CHECK(machine_word(cpu, stack + 4) == 0x202);
        machine_set(cpu, UC_X86_REG_AX, 0x1234);
        machine_set(cpu, UC_X86_REG_BX, 0x3205);
        machine_set(cpu, UC_X86_REG_CX, 0x4567);
        machine_set(cpu, UC_X86_REG_DX, 0x89ab);
        machine_put_word(cpu, stack + 4, 0x203);
    } else {
        CHECK((ax >> 8) == 0x30);
        machine_set(cpu, UC_X86_REG_AX, f->selected);
        machine_set(cpu, UC_X86_REG_BX, 0xaaaa);
        machine_set(cpu, UC_X86_REG_CX, 0xbbbb);
        machine_set(cpu, UC_X86_REG_DX, 0xcccc);
        machine_put_word(cpu, stack + 4, 0x202);
    }
}
static void verify_version(machine_bytes payload, const uint32_t *offset)
{
    static const char *names[] = {"WIN.COM", "VMM32.VXD", "WININIT.EXE", "CONAGENT.EXE"};
    static const uint16_t selections[] = {0x0a07, 0x0007, 0x0008, 0x3205, 0x0008};
    static const uint8_t predecessor[] = {0xcd, 0xfe, 0xcf};
    uint32_t at = offset[VERSIONS];
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        size_t n = strlen(names[i]);
        CHECK(*machine_slice(payload, at++, 1) == n);
        CHECK(!memcmp(machine_slice(payload, at, n), names[i], n)); at += (uint32_t)n;
        CHECK(*machine_slice(payload, at++, 1) == 7);
        CHECK(*machine_slice(payload, at++, 1) == (i == 3 ? 0 : 10));
    }
    CHECK(*machine_slice(payload, at, 1) == 0);
    for (unsigned i = 0; i < sizeof(selections) / sizeof(selections[0]); ++i) {
        version_fixture f = {selections[i], 0};
        uc_engine *cpu = machine_open(UC_MODE_16, 0x110000);
        uc_hook hook;
        UC(uc_mem_write(cpu, DRIVER, payload.data, payload.size));
        UC(uc_mem_write(cpu, 0x31100, predecessor, sizeof(predecessor)));
        machine_put(cpu, DRIVER + offset[OLD21], 0x31000100);
        machine_set(cpu, UC_X86_REG_SS, 0x5000);
        machine_set(cpu, UC_X86_REG_AX, i == 4 ? 0x3305 : 0x3306);
        machine_set(cpu, UC_X86_REG_DS, 0x4444);
        machine_set(cpu, UC_X86_REG_ES, 0x5555);
        machine_set(cpu, UC_X86_REG_SI, 0x6666);
        machine_set(cpu, UC_X86_REG_DI, 0x7777);
        machine_set(cpu, UC_X86_REG_BP, 0x8888);
        machine_set(cpu, UC_X86_REG_EFLAGS, 2);
        UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)version_dos, &f, 1, 0));
        invoke(cpu, offset[VERSION_ENTRY], RETURN_IP, 1);
        CHECK(f.calls == (i == 4 ? 1u : 2u));
        CHECK(machine_reg(cpu, UC_X86_REG_AX) == 0x1234);
        CHECK(machine_reg(cpu, UC_X86_REG_BX) == (i < 3 ? selections[i] : 0x3205u));
        CHECK(machine_reg(cpu, UC_X86_REG_CX) == 0x4567);
        CHECK(machine_reg(cpu, UC_X86_REG_DX) == 0x89ab);
        CHECK(machine_reg(cpu, UC_X86_REG_DS) == 0x4444);
        CHECK(machine_reg(cpu, UC_X86_REG_ES) == 0x5555);
        CHECK(machine_reg(cpu, UC_X86_REG_SI) == 0x6666);
        CHECK(machine_reg(cpu, UC_X86_REG_DI) == 0x7777);
        CHECK(machine_reg(cpu, UC_X86_REG_BP) == 0x8888);
        CHECK((machine_reg(cpu, UC_X86_REG_EFLAGS) & 0xffff) == 0x203);
        UC(uc_close(cpu));
    }
}

static void startup_predecessor(uc_engine *cpu, uint32_t number, void *context)
{
    unsigned *calls = context;
    uint32_t stack = 16 * machine_reg(cpu, UC_X86_REG_SS) + machine_reg(cpu, UC_X86_REG_SP);
    CHECK(number == 0xfd);
    ++*calls;
    /* Existing 1605 observer calls its predecessor with live interrupt FLAGS;
     * other notifications tail-chain the original interrupt frame. */
    CHECK(machine_word(cpu, stack + 4) == (machine_reg(cpu, UC_X86_REG_AX) == 0x1605 ? 2 : 0x202));
    machine_set(cpu, UC_X86_REG_AX, 0xbeef);
    machine_set(cpu, UC_X86_REG_CX, 0x2468);
    machine_put_word(cpu, stack + 4, 0x203);
}

static void verify_startup_version(machine_bytes payload, const uint32_t *offset)
{
    static const struct { uint16_t function, windows, dos; } cases[] = {
        {0x1605, 0x0400, 7}, {0x1605, 0x040a, 0x0a07}, {0x1605, 0x0400, 7},
        {0x1605, 0x030a, 7}, {0x1605, 0x040a, 0x0a07}, {0x1604, 0, 0x0a07},
        {0x1606, 0x040a, 7}, {0x1605, 0x045a, 8}, {0x1606, 0x045a, 7},
        {0x1605, 0x0400, 7}
    };
    static const uint8_t predecessor[] = {0xcd, 0xfd, 0xcf};
    unsigned calls = 0;
    uc_engine *cpu = machine_open(UC_MODE_16, 0x110000);
    uc_hook hook;
    UC(uc_mem_write(cpu, DRIVER, payload.data, payload.size));
    UC(uc_mem_write(cpu, 0x31100, predecessor, sizeof(predecessor)));
    machine_put(cpu, DRIVER + offset[OLD2F], 0x31000100);
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)startup_predecessor, &calls, 1, 0));
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        machine_set(cpu, UC_X86_REG_SS, 0x5000);
        machine_set(cpu, UC_X86_REG_AX, cases[i].function);
        machine_set(cpu, UC_X86_REG_DI, cases[i].windows);
        machine_set(cpu, UC_X86_REG_BX, 0x1234);
        machine_set(cpu, UC_X86_REG_CX, 0);
        machine_set(cpu, UC_X86_REG_DX, 0);
        machine_set(cpu, UC_X86_REG_DS, 0x4444);
        machine_set(cpu, UC_X86_REG_ES, 0x5555);
        machine_set(cpu, UC_X86_REG_SI, 0x6666);
        machine_set(cpu, UC_X86_REG_BP, 0x7777);
        machine_set(cpu, UC_X86_REG_EFLAGS, 2);
        invoke(cpu, offset[STARTUP_ENTRY], RETURN_IP, 1);
        CHECK(calls == i + 1);
        CHECK(machine_word(cpu, DRIVER + offset[AGENT_VERSION]) == cases[i].dos);
        CHECK(machine_reg(cpu, UC_X86_REG_AX) == 0xbeef && machine_reg(cpu, UC_X86_REG_CX) == 0x2468);
        CHECK(machine_reg(cpu, UC_X86_REG_DI) == cases[i].windows && machine_reg(cpu, UC_X86_REG_BX) == 0x1234);
        CHECK(machine_reg(cpu, UC_X86_REG_DS) == 0x4444 && machine_reg(cpu, UC_X86_REG_ES) == 0x5555);
        CHECK(machine_reg(cpu, UC_X86_REG_SI) == 0x6666 && machine_reg(cpu, UC_X86_REG_BP) == 0x7777);
        CHECK(machine_reg(cpu, UC_X86_REG_DX) == 0 && (machine_reg(cpu, UC_X86_REG_EFLAGS) & 0xffff) == 0x203);
    }
    UC(uc_close(cpu));
}

/* A native provider can return values beyond the 16-bit ABI. Preserve
   them and its errors without issuing a second request. */
typedef struct { uint16_t fn; uint32_t ax, bx, cx, dx; } xms_reply;

static void xms_provider(uc_engine *cpu, uint32_t number, void *context)
{
    const xms_reply *reply = context;
    CHECK(number == 0xfc);
    CHECK((machine_reg(cpu, UC_X86_REG_AX) & 0xff00) == reply->fn);
    CHECK(machine_reg(cpu, UC_X86_REG_EDX) == 65537);
    machine_set(cpu, UC_X86_REG_EAX, reply->ax);
    machine_set(cpu, UC_X86_REG_EBX, reply->bx);
    machine_set(cpu, UC_X86_REG_ECX, reply->cx);
    machine_set(cpu, UC_X86_REG_EDX, reply->dx);
}

static void verify_xms(machine_bytes payload, const uint32_t *offset)
{
    static const uint8_t prologue[] = {0xeb, 3, 0x90, 0x90, 0x90};
    static const uint8_t provider[] = {0xcd, 0xfc, 0xcb};
    xms_reply tests[] = {
        {0x8800, 0x12345, 0, 0x123fffff, 0x23456},
        {0x8800, 0, 0xa0, 0x123fffff, 0},
        {0x8900, 1, 0, 0x12345678, 0x3456},
        {0x8900, 0, 0xa1, 0x12345678, 0},
        {0x0800, 300, 0, 0x12345678, 500},
        {0x0800, 500, 0, 0x12345678, 300}
    };
    CHECK(!memcmp(machine_slice(payload, offset[XMS], sizeof(prologue)), prologue, sizeof(prologue)));
    for (unsigned i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
        uc_engine *cpu = machine_open(UC_MODE_16, 0x110000);
        uc_hook hook;
        UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)xms_provider, &tests[i], 1, 0));
        UC(uc_mem_write(cpu, DRIVER, payload.data, payload.size));
        UC(uc_mem_write(cpu, 0x31100, provider, sizeof(provider)));
        machine_put(cpu, DRIVER + offset[XMS_ENTRY], 0x31000100);
        machine_set(cpu, UC_X86_REG_SS, 0x5000);
        machine_set(cpu, UC_X86_REG_AX, tests[i].fn);
        machine_set(cpu, UC_X86_REG_EDX, 65537);
        invoke(cpu, offset[XMS], RETURN_IP, 0);
        CHECK(machine_reg(cpu, UC_X86_REG_EAX) == (i == 5 ? 300 : tests[i].ax));
        CHECK(machine_reg(cpu, UC_X86_REG_EBX) == tests[i].bx);
        CHECK(machine_reg(cpu, UC_X86_REG_ECX) == tests[i].cx);
        CHECK(machine_reg(cpu, UC_X86_REG_EDX) == (i == 5 ? 500 : tests[i].dx));
        UC(uc_close(cpu));
    }
}

static void verify_xms_handoff(uc_engine *cpu, const uint32_t *offset)
{
    /* The provider returns the same F000:2000 DOS cached before installation. */
    static const uint8_t provider[] = {0x68,0,0xf0,0x07,0xbb,0,0x20,0xcf};
    static const uint8_t cached[] = {0xea,0,0x20,0,0xf0};
    static const uint8_t windows[] = {0xb8,0x78,0x56,0xcb};
    static const struct { uint16_t event, version, dx, cx; } cases[] = {
        {0,0,0,0}, {0x1605,0x0400,1,0}, {0x1605,0x0400,0,1},
        {0x1605,0x0400,0,0}, {0x1606,0x0400,1,0}, {0x1606,0x0400,0,0},
        {0x1605,0x040a,0,0}, {0x1606,0x040a,0,0},
        {0x1605,0x045a,0,0}, {0x1606,0x045a,0,0}
    };
    CHECK(machine_get(cpu, DRIVER + offset[XMS_ENTRY]) == 0xf0002005u);
    UC(uc_mem_write(cpu, DRIVER + 0xf000, cached, sizeof(cached)));
    CHECK(machine_get(cpu, 0x2f * 4) == 0x20000000u + offset[ROOT_DISPATCH]);
    UC(uc_mem_write(cpu, 0x35100, provider, sizeof(provider)));
    machine_put(cpu, DRIVER + offset[OLD2F], 0x35000100);
    machine_set(cpu, UC_X86_REG_SS, 0x5000);
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        if (cases[i].event) {
            machine_set(cpu, UC_X86_REG_AX, cases[i].event);
            machine_set(cpu, UC_X86_REG_DI, cases[i].version);
            machine_set(cpu, UC_X86_REG_DX, cases[i].dx);
            machine_set(cpu, UC_X86_REG_CX, cases[i].cx);
            invoke(cpu, offset[ROOT_DISPATCH], RETURN_IP, 1);
            CHECK(machine_reg(cpu, UC_X86_REG_CX) == cases[i].cx);
        }
        machine_set(cpu, UC_X86_REG_AX, 0x4310);
        machine_set(cpu, UC_X86_REG_ES, 0);
        machine_set(cpu, UC_X86_REG_BX, 0);
        invoke(cpu, offset[ROOT_DISPATCH], RETURN_IP, 1);
        CHECK(machine_reg(cpu, UC_X86_REG_ES) == 0xf000u);
        CHECK(machine_reg(cpu, UC_X86_REG_BX) == 0x2000u);
        CHECK(machine_reg(cpu, UC_X86_REG_AX) == 0x4310);
        CHECK((machine_reg(cpu, UC_X86_REG_EFLAGS) & 0xffff) == 0x202);
        machine_set(cpu, UC_X86_REG_AX, 0x0600);
        invoke(cpu, 0xf000, RETURN_IP, 0);
        CHECK(machine_reg(cpu, UC_X86_REG_AX) == 0x1234);
    }
    /* After Windows takes the chain tail the original DOS pointer follows it. */
    UC(uc_mem_write(cpu, DRIVER + offset[XMS], windows, sizeof(windows)));
    UC(uc_ctl_remove_cache(cpu, DRIVER + offset[XMS], DRIVER + offset[XMS] + 5));
    machine_set(cpu, UC_X86_REG_AX, 0x0600);
    invoke(cpu, 0xf000, RETURN_IP, 0);
    CHECK(machine_reg(cpu, UC_X86_REG_AX) == 0x5678);
}

static void verify_options(machine_bytes payload, const uint32_t *offset)
{
    const char command[] = "/Logo=D:\\OS.BMP /RoOt=C:\\WIN\\ /root=Y:\\SECOND\r";
    const char root[] = "C:\\WIN\\SYSTEM.DAT";
    const char logo[] = "D:\\OS.BMP";
    uc_engine *cpu = machine_open(UC_MODE_16, 0x110000);
    UC(uc_mem_write(cpu, DRIVER, payload.data, payload.size));
    machine_put(cpu, DRIVER + offset[REQUEST], 0x30000100);
    machine_put(cpu, REQUEST_HEADER + 18, 0x30000400);
    UC(uc_mem_write(cpu, 0x30400, command, sizeof(command)));
    machine_set(cpu, UC_X86_REG_SS, 0x5000);
    machine_set(cpu, UC_X86_REG_DS, 0x2000);
    invoke(cpu, offset[PARSE_ROOT], DRIVER + 0xff0, 0);
    CHECK(!(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    machine_equal(cpu, DRIVER + offset[ROOT_PATH], root, sizeof(root));
    invoke(cpu, offset[PARSE_LOGO], DRIVER + 0xff0, 0);
    machine_equal(cpu, DRIVER + offset[LOGO_PATH], logo, sizeof(logo));
    CHECK((machine_word(cpu, DRIVER + offset[LOGO_ENABLED]) & 255) == 1);
    UC(uc_close(cpu));
}

static void verify_cache_query(machine_bytes payload, const uint32_t *offset)
{
    static const uint8_t unchanged[] = {0xcf};
    static const uint8_t answered[] = {0xb8, 1, 0, 0xcf};
    static const uint8_t pointer[] = {0xbb, 0x78, 0x56, 0xcf};
    static const uint8_t segment[] = {0x0e, 0x07, 0xcf};
    static const struct {
        const uint8_t *code;
        size_t length;
        uint16_t ax, es, bx;
    } cases[] = {
        {unchanged, sizeof(unchanged), 0, 0x4444, 0x1234},
        {answered, sizeof(answered), 1, 0x4444, 0x1234},
        {pointer, sizeof(pointer), 0x4b29, 0x4444, 0x5678},
        {segment, sizeof(segment), 0x4b29, 0x3100, 0x1234}
    };
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        uc_engine *cpu = machine_open(UC_MODE_16, 0x110000);
        UC(uc_mem_write(cpu, DRIVER, payload.data, payload.size));
        UC(uc_mem_write(cpu, 0x31100, cases[i].code, cases[i].length));
        machine_put(cpu, DRIVER + offset[OLD2F], 0x31000100);
        machine_set(cpu, UC_X86_REG_SS, 0x5000);
        machine_set(cpu, UC_X86_REG_AX, 0x4b29);
        machine_set(cpu, UC_X86_REG_BX, 0x1234);
        machine_set(cpu, UC_X86_REG_ES, 0x4444);
        invoke(cpu, offset[ROOT_DISPATCH], RETURN_IP, 1);
        CHECK(machine_reg(cpu, UC_X86_REG_AX) == cases[i].ax);
        CHECK(machine_reg(cpu, UC_X86_REG_ES) == cases[i].es);
        CHECK(machine_reg(cpu, UC_X86_REG_BX) == cases[i].bx);
        UC(uc_close(cpu));
    }
}

static void verify_logo(machine_bytes payload, const uint32_t *offset)
{
    static const struct { uint32_t actual, declared, field, value; int valid; } cases[] = {
        {129078,129078,0,0,1}, {129080,129080,0,0,1},
        {129080,129078,0,0,1}, {129077,129078,0,0,0},
        {129078,129080,0,0,0}, {129078,129077,0,0,0},
        {129080,129080,18,321,0}, {129080,129080,22,399,0},
        {129080,129080,10,1079,0}, {129080,129080,30,1,0},
        {129080,129080,34,127999,0}, {129080,129080,46,257,0},
        {129080,129080,34,128000,1}, {129080,129080,46,256,1}
    };
    uc_engine *cpu = machine_open(UC_MODE_16, 0x110000);
    UC(uc_mem_write(cpu, DRIVER, payload.data, payload.size));
    for (unsigned i = 0; i < sizeof(cases)/sizeof(cases[0]); ++i) {
        uint8_t zero[54] = {0};
        uint32_t h = DRIVER + offset[LOGO_HEADER];
        UC(uc_mem_write(cpu,h,zero,sizeof(zero)));
        machine_put_word(cpu,h,0x4d42); machine_put(cpu,h+2,cases[i].declared);
        machine_put(cpu,h+10,1078); machine_put(cpu,h+14,40);
        machine_put(cpu,h+18,320); machine_put(cpu,h+22,400);
        machine_put(cpu,h+26,0x00080001);
        if(cases[i].field) machine_put(cpu,h+cases[i].field,cases[i].value);
        machine_set(cpu,UC_X86_REG_CS,0x2000); machine_set(cpu,UC_X86_REG_DS,0x2000);
        machine_set(cpu,UC_X86_REG_SS,0x5000); machine_set(cpu,UC_X86_REG_SP,0x8000);
        machine_put_word(cpu,0x58000,0xff0); machine_set(cpu,UC_X86_REG_EAX,cases[i].actual);
        UC(uc_emu_start(cpu,DRIVER+offset[LOGO_VALIDATE],DRIVER+0xff0,1000000,2000));
        CHECK(machine_reg(cpu,UC_X86_REG_IP)==0xff0 && machine_reg(cpu,UC_X86_REG_SP)==0x8002);
        CHECK(!(machine_reg(cpu,UC_X86_REG_EFLAGS)&1)==cases[i].valid);
    }
    UC(uc_close(cpu));
}

/* Exercise XP NTIO's strategy, dispatch and completion, including a PRN
 * request nested in a blocking CON read. Only the BIOS keystroke is supplied. */
static void character_request(uc_engine *cpu, uint32_t ip, uint32_t request)
{
    machine_set(cpu, UC_X86_REG_ES, 0x3000);
    machine_set(cpu, UC_X86_REG_BX, request);
    machine_set(cpu, UC_X86_REG_CS, 0x70);
    machine_set(cpu, UC_X86_REG_SP, 0x8000);
    machine_put(cpu, 16 * machine_reg(cpu, UC_X86_REG_SS) + 0x8000, 0x30000ff0);
    UC(uc_emu_start(cpu, BIOS + 0x1ec, RETURN_IP, 1000000, 100));
    machine_set(cpu, UC_X86_REG_CS, 0x70);
    machine_set(cpu, UC_X86_REG_SP, 0x8000);
    UC(uc_emu_start(cpu, BIOS + ip, RETURN_IP, 1000000, 2000));
    if (machine_reg(cpu, UC_X86_REG_CS) != 0x3000) {
        uc_context *state;
        uint32_t resume = 16 * machine_reg(cpu, UC_X86_REG_CS) + machine_reg(cpu, UC_X86_REG_IP);
        CHECK(request == 0x500);
        UC(uc_context_alloc(cpu, &state));
        UC(uc_context_save(cpu, state));
        machine_set(cpu, UC_X86_REG_SS, 0x6000);
        machine_put_word(cpu, 0x30710, 0);
        character_request(cpu, 0x1fc, 0x600);
        UC(uc_context_restore(cpu, state));
        UC(uc_context_free(state));
        UC(uc_emu_start(cpu, resume, RETURN_IP, 1000000, 2000));
    }
    CHECK(machine_reg(cpu, UC_X86_REG_SP) == 0x8004);
    CHECK((machine_word(cpu, 0x30003 + request) & 0xff00) == 0x100);
}

static void verify_character_view(uc_engine *cpu, compat_fixture *f, uint32_t vector)
{
    const uint32_t con = 0x30500, prn = 0x30600;
    uint32_t outer = 0x30000500;
    machine_set(cpu, UC_X86_REG_EFLAGS, 0x202);
    machine_set(cpu, UC_X86_REG_BP, 0xabcd);
    machine_put(cpu, con + 14, 0x30000700);
    machine_put_word(cpu, con + 18, 1);
    machine_put_word(cpu, prn + 2, 0x13);
    machine_put_word(cpu, prn + 13, 0x6505);
    machine_put(cpu, prn + 19, 0x30000710);
    character_request(cpu, 0x1fc, 0x600);
    CHECK(machine_word(cpu, 0x30710) == 0x50);
    CHECK(machine_get(cpu, 0x806) == vector);
    /* A bad device command must finish normally with a DOS error. */
    machine_put_word(cpu, con + 2, 0xff);
    machine_set(cpu, UC_X86_REG_ES, 0x3000);
    machine_set(cpu, UC_X86_REG_BX, 0x500);
    machine_set(cpu, UC_X86_REG_CS, 0x70);
    machine_set(cpu, UC_X86_REG_SP, 0x8000);
    machine_put(cpu, 0x58000, 0x30000ff0);
    machine_put(cpu, BIOS + 0x18, outer);
    UC(uc_emu_start(cpu, BIOS + 0x1f7, RETURN_IP, 1000000, 2000));
    CHECK(machine_word(cpu, con + 3) == 0x8103);
    CHECK(machine_word(cpu, con + 18) == 0); /* NTIO reports no bytes completed. */
    machine_put_word(cpu, con + 18, 1);
    CHECK(machine_get(cpu, 0x806) == vector);
    machine_put_word(cpu, con + 2, 5);
    character_request(cpu, 0x1f7, 0x500);
    CHECK((machine_word(cpu, con + 13) & 255) == 'a');
    machine_put_word(cpu, con + 2, 4);
    f->key = 0x4d00;
    character_request(cpu, 0x1f7, 0x500);
    CHECK((machine_word(cpu, BIOS + 12) & 255) == 0x4d);
    character_request(cpu, 0x1f7, 0x500);
    CHECK((machine_word(cpu, 0x30700) & 255) == 0x4d);
    CHECK(!(machine_word(cpu, BIOS + 12) & 255));
    f->nested = 1;
    character_request(cpu, 0x1f7, 0x500);
    CHECK((machine_word(cpu, BIOS + 12) & 255) == 3);
    CHECK(machine_get(cpu, BIOS + 0x18) == outer);
    CHECK(machine_word(cpu, 0x30710) == 0x50);
    character_request(cpu, 0x1f7, 0x500);
    CHECK((machine_word(cpu, 0x30700) & 255) == 3);
    CHECK(!(machine_word(cpu, BIOS + 12) & 255));
    CHECK(machine_reg(cpu, UC_X86_REG_BP) == 0xabcd);
    CHECK(machine_get(cpu, 0x806) == vector && machine_get(cpu, 0x7b0) == 0x20202020);
}

static void verify_installed(uc_engine *cpu, compat_fixture *f, machine_bytes payload, const uint32_t *offset,
    const uint8_t before[512])
{
    static const unsigned resident[] = {MULTIPLEX, READ_VECTOR, SWAP_VECTOR, INT19, LPT_STRATEGY,
        LPT_INTERRUPT, COM_INTERRUPT, KEYBOARD_ENTRY, COLLECT_RMD};
    static const struct { int reg; uint32_t value; } saved[] = {
        {UC_X86_REG_EAX, 0x12345678}, {UC_X86_REG_EBX, 0x23456789}, {UC_X86_REG_ECX, 0x34567890},
        {UC_X86_REG_EDX, 0x456789ab}, {UC_X86_REG_ESI, 0x56789abc}, {UC_X86_REG_EDI, 0x6789abcd},
        {UC_X86_REG_EBP, 0x789abcde}, {UC_X86_REG_ESP, 0x8000},
        {UC_X86_REG_DS, 0x4444}, {UC_X86_REG_ES, 0x3333}, {UC_X86_REG_FS, 0x5555}, {UC_X86_REG_GS, 0x6666},
        {UC_X86_REG_EFLAGS, 0xa47}
    };
    static const struct { unsigned symbol; uint32_t at; } transfers[] = {
        {READ_VECTOR, 0x31100}, {LPT_STRATEGY, 0x8ec}, {LPT_INTERRUPT, 0x911}, {COM_INTERRUPT, 0x91e}
    };
    uint8_t return_hook[] = {0x9c,0x2e,0xff,0x0e,0,0,0x75,1,0x90,0x9d,0xca,2,0};
    static const uint8_t a20_handler[] = {0xb4, 0x42, 0xcf};
    static const uint8_t clear = 0, ready = 1, invalid_request = 0xff;
    uint8_t after[512], stack[16], ivt[1024];
    const uint16_t end = machine_word(cpu, REQUEST_HEADER + 0x0e);
    const uint32_t ptr = machine_get(cpu, 0x790);
    const uint32_t vector = 0x20000000 + offset[INT13];
    size_t i, j;
    CHECK(offset[IOS_PREPARE] >= end);
    CHECK(offset[PARSE_ROOT] >= end && offset[PARSE_LOGO] >= end);
    CHECK(offset[ROOT_PATH] < end && offset[LOGO_PATH] < end);
    return_hook[4] = (uint8_t)offset[K_COUNTER];
    return_hook[5] = (uint8_t)(offset[K_COUNTER] >> 8);
    CHECK(!memcmp(machine_slice(payload, offset[K_RETURN], sizeof(return_hook)), return_hook, sizeof(return_hook)));
    for (i = 0; i < sizeof(resident) / sizeof(resident[0]); ++i) CHECK(offset[resident[i]] < end);
    CHECK((ptr >> 16) == 0x2000);
    machine_equal(cpu, DRIVER + (ptr & 0xffffu) + 10, "LPT3    ", 8);
    machine_equal(cpu, DRIVER + (ptr & 0xffffu) + 28, "COM2    ", 8);
    CHECK(machine_get(cpu, DRIVER + (ptr & 0xffffu) + 18) == 0x007000c6);
    UC(uc_mem_read(cpu, BIOS, after, sizeof(after)));
    CHECK(machine_get(cpu, BIOS + 0x5d) == 0x20000000 + offset[VERSIONS]);
    for (i = 0; i < sizeof(after); ++i) {
        if ((i < 0x5d || i >= 0x61) && (i < 0x90 || i >= 0x94) && (i < 0xb4 || i >= 0xb8) &&
            (i < 0x106 || i >= 0x10a) && (i < 0x17d || i >= 0x181))
            CHECK(after[i] == before[i]);
    }
    CHECK(machine_get(cpu, 0x806) == vector && machine_get(cpu, 0x7b4) == vector &&
        machine_get(cpu, 0x13 * 4) == vector);

    machine_set(cpu, UC_X86_REG_DS, 0x3100);
    machine_set(cpu, UC_X86_REG_DX, 0x100);
    machine_set(cpu, UC_X86_REG_ES, 0x3200);
    machine_set(cpu, UC_X86_REG_BX, 0x200);
    invoke(cpu, offset[SWAP_VECTOR], RETURN_IP, 1);
    CHECK(machine_get(cpu, 0x7b4) == 0x31000100 && machine_get(cpu, 0x806) == 0x32000200);
    CHECK(machine_reg(cpu, UC_X86_REG_DS) == 0x2000 && machine_reg(cpu, UC_X86_REG_ES) == 0x2000);
    CHECK(machine_reg(cpu, UC_X86_REG_DX) == offset[INT13] && machine_reg(cpu, UC_X86_REG_BX) == offset[INT13]);

    /* IOS returns the exact pair from the previous exchange. */
    invoke(cpu, offset[SWAP_VECTOR], RETURN_IP, 1);
    CHECK(machine_get(cpu, 0x7b4) == vector && machine_get(cpu, 0x806) == vector);
    invoke(cpu, offset[SWAP_VECTOR], RETURN_IP, 1);
    CHECK(machine_get(cpu, 0x7b4) == 0x31000100 && machine_get(cpu, 0x806) == 0x32000200);
    for (i = 0; i < sizeof(saved) / sizeof(saved[0]); ++i) machine_set(cpu, saved[i].reg, saved[i].value);
    UC(uc_mem_read(cpu, 0x58000, stack, sizeof(stack)));
    for (i = 0; i < sizeof(transfers) / sizeof(transfers[0]); ++i) {
        invoke(cpu, offset[transfers[i].symbol], transfers[i].at, 1);
        for (j = 0; j < sizeof(saved) / sizeof(saved[0]); ++j) CHECK(machine_reg(cpu, saved[j].reg) == saved[j].value);
        if (!i) machine_equal(cpu, 0x58000, stack, sizeof(stack));
    }
    verify_character_view(cpu, f, 0x32000200);
    UC(uc_mem_write(cpu, 0x31100, a20_handler, sizeof(a20_handler)));
    UC(uc_mem_write(cpu, 0x80, "1234567890abcdef", 16));
    machine_set(cpu, UC_X86_REG_DS, 0x2000);
    invoke(cpu, offset[A20_CALLBACK], RETURN_IP, 0);
    CHECK(machine_reg(cpu, UC_X86_REG_AH) == 0x42 && machine_reg(cpu, UC_X86_REG_DS) == 0x2000);

    machine_equal(cpu, DRIVER + offset[RMD_READY], &clear, 1);
    machine_set(cpu, UC_X86_REG_AX, 0x1690);
    machine_set(cpu, UC_X86_REG_BX, 0);
    machine_set(cpu, UC_X86_REG_ES, 0);
    invoke(cpu, offset[MULTIPLEX], RETURN_IP, 1);
    machine_equal(cpu, DRIVER + offset[RMD_READY], &ready, 1);
    CHECK(machine_word(cpu, DRIVER + offset[R_COUNT]) == 1);
    CHECK(machine_get(cpu, DRIVER + offset[R_HIMEM]) == 0x10000000);
    invoke(cpu, offset[INT19], 0xf1000, 1);
    CHECK(machine_get(cpu, 0x13 * 4) == 0x32000200);
    UC(uc_mem_read(cpu, 0, ivt, sizeof(ivt)));
    UC(uc_mem_write(cpu, REQUEST_HEADER + 2, &invalid_request, 1));
    invoke(cpu, offset[STRATEGY_INTERRUPT], RETURN_IP, 0);
    CHECK(machine_word(cpu, REQUEST_HEADER + 3) == 0x8103);
    machine_equal(cpu, 0, ivt, sizeof(ivt));
    verify_xms_handoff(cpu, offset);
}

static void bios_device(uc_engine *cpu, uint32_t address, const uint16_t header[5], const char *name)
{
    UC(uc_mem_write(cpu, address, header, 5 * sizeof(uint16_t)));
    UC(uc_mem_write(cpu, address + 10, name, 8));
}

void run_compat(machine_bytes payload, machine_bytes offsets, machine_bytes ntio)
{
    static const char *names[] = {"good", "open-lpt3", "open-com2", "wrong-name", "wrong-attribute",
        "wrong-strategy", "cycle", "missing-predecessor", "duplicate-ios", "duplicate-compat", "unbounded-sft",
        "invalid-root", "duplicate-setver", "bad-cdev", "bad-table", "bad-abi","bad-xms"};
    static const unsigned vectors[] = {0x13, 0x19, 0x25, 0x26, 0x2f, 0x16};
    static const uint16_t lpt[] = {0xb4, 0x70, 0xa8c0, 0x1ec, 0x211};
    static const uint16_t com[] = {0xc6, 0x70, 0x8000, 0x1ec, 0x21e};
    static const uint16_t himem[] = {0xffff, 0xffff, 0x8000, 0, 0};
    static const uint8_t devmark[] = {'D',0,0x10,0x40,0,0,0,0,'H','I','M','E','M',' ',' ',' '};
    uint32_t offset[SYMBOLS];
    unsigned i, which;
    CHECK(offsets.size == sizeof(offset) && payload.size < 65536);
    memcpy(offset, offsets.data, sizeof(offset));
    verify_version(payload, offset);
    verify_xms(payload, offset);
    verify_options(payload, offset);
    verify_cache_query(payload, offset);
    verify_startup_version(payload, offset);
    verify_logo(payload, offset);
    for (i = 0; i < SYMBOLS; ++i) CHECK(offset[i] < payload.size);
    fputs("{\"result\":\"pass\",\"scope\":\"real instructions, synthetic DOS data\",\"cases\":[", stdout);
    for (which = 0; which < sizeof(names) / sizeof(names[0]); ++which) {
        static const uint8_t empty[32] = {0};
        const char *command = which == INVALID_ROOT ? "/ROOT=relative" : "";
        uint8_t before[512], ivt[1024];
        compat_fixture context = { which, 0, 0 };
        uc_engine *cpu = machine_open(UC_MODE_16, 0x110000);
        uc_hook hook;
        uint16_t status;
        UC(uc_mem_write(cpu, DRIVER, payload.data, payload.size));
        UC(uc_mem_write(cpu, BIOS, ntio.data, ntio.size));
        machine_put_word(cpu, BIOS + 0x106, 0x1110);
        if (which == BAD_CDEV) machine_put_word(cpu, BIOS + 0x17d, 0x44);
        /* Standard XMS prologue and an identifiable provider body. */
        const uint8_t himem_entry[] = {0xeb,3,0x90,0x90,0x90,0xb8,0x34,0x12,0xcb};
        UC(uc_mem_write(cpu, 0xf2000, himem_entry, sizeof(himem_entry)));
        if (which == BAD_XMS) machine_put_word(cpu, 0xf2000, 0x90eb);
        if (which == BAD_ABI) machine_put_word(cpu, BIOS + 0x17f, 0x4000);
        if (which == BAD_TABLE) machine_put_word(cpu, BIOS + 0x1fa, 0);
        /* DOS initializes the published SETVER pointer to zero. */
        machine_put(cpu, BIOS + 0x5d, which == DUPLICATE_SETVER ? 0x10000020 : 0);
        machine_put(cpu, 0x724, 0x00700090);
        machine_put(cpu, 0x790, 0x007000a2);
        bios_device(cpu, 0x7a2, lpt, "LPT3    ");
        bios_device(cpu, 0x7b4, com, "COM2    ");
        machine_put(cpu, 0x7c6, 0x10000000);
        UC(uc_mem_write(cpu, 0xfff0, devmark, sizeof(devmark)));
        bios_device(cpu, 0x10000, himem, "HIMEM   ");
        for (i = 0; i < sizeof(vectors) / sizeof(vectors[0]); ++i) machine_put(cpu, vectors[i] * 4, 0xf0001000);
        machine_set(cpu, UC_X86_REG_CS, 0x2000);
        machine_set(cpu, UC_X86_REG_DS, 0x2000);
        machine_set(cpu, UC_X86_REG_ES, 0x3000);
        machine_set(cpu, UC_X86_REG_BX, 0x100);
        machine_set(cpu, UC_X86_REG_SS, 0x5000);
        machine_set(cpu, UC_X86_REG_SP, 0x8000);
        machine_set(cpu, UC_X86_REG_EFLAGS, 0x202);
        machine_put(cpu, DRIVER + offset[REQUEST], 0x30000100);
        UC(uc_mem_write(cpu, REQUEST_HEADER, empty, sizeof(empty)));
        machine_put(cpu, 0x30112, 0x30000400);
        UC(uc_mem_write(cpu, 0x30400, command, strlen(command) + 1));
        machine_put(cpu, 0x58000, 0x30000ff0);
        if (which == WRONG_NAME) UC(uc_mem_write(cpu, 0x7ac, "BAD!", 4));
        if (which == WRONG_ATTRIBUTE) machine_put_word(cpu, 0x7a6, 0x8000);
        if (which == WRONG_STRATEGY) machine_put_word(cpu, 0x7ba, 0x999);
        if (which == CYCLE) machine_put(cpu, 0x724, 0x00700024);
        if (which == MISSING_PREDECESSOR) machine_put_word(cpu, 0x724, 0xffff);
        if (which == OPEN_LPT3 || which == OPEN_COM2) {
            machine_put_word(cpu, 0x40200, 1);
            machine_put_word(cpu, 0x40205, 0x80);
            machine_put(cpu, 0x40207, 0x00700000 + (which == OPEN_LPT3 ? 0xa2u : 0xb4u));
        }
        UC(uc_mem_read(cpu, BIOS, before, sizeof(before)));
        UC(uc_mem_read(cpu, 0, ivt, sizeof(ivt)));
        UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)dos_lookup, &context, 1, 0));
        UC(uc_emu_start(cpu, DRIVER + machine_word(cpu, DRIVER + 8), RETURN_IP, 1000000, 30000));
        CHECK(machine_reg(cpu, UC_X86_REG_CS) == 0x3000);
        status = machine_word(cpu, REQUEST_HEADER + 3);
        if (which == GOOD) {
            CHECK(status == 0x100);
            verify_installed(cpu, &context, payload, offset, before);
        } else {
            CHECK(status == 0x810c);
            CHECK(machine_get(cpu, 0xf2000) == (which == BAD_XMS ? 0x909090ebu : 0x909003ebu));
            machine_equal(cpu, BIOS, before, sizeof(before));
            machine_equal(cpu, 0, ivt, sizeof(ivt));
            CHECK(machine_word(cpu, REQUEST_HEADER + 0x0e) == 0);
        }
        printf("%s{\"case\":\"%s\",\"status\":\"0x%x\"}", which ? "," : "", names[which], status);
        UC(uc_close(cpu));
    }
    puts("]}");
}
