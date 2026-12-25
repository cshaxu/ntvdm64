#include <stdint.h>
#include <stdio.h>
#include <windows.h>

#include <insignia.h>
#include <host_def.h>
#include <xt.h>
#include <c_page.h>
#include <c_tlb.h>
#include "ntvdm-exe/session/session.h"
#include "ntvdm-exe/softpc/mvdm_softpc_guest_memory.h"

#ifndef SPC486
#error This fixture must use the SPC486 worker profile
#endif

extern void *setup_global_data_ptr(void);
extern void setup_vga_globals(void);
extern void sas_init(uint32_t);
extern void sas_term(void);
extern void c_cpu_init(void);
extern void c_cpu_simulate(void);
extern int c_setCS(uint16_t), c_setDS(uint16_t), c_setSS(uint16_t);
extern void c_setIP(uint16_t), c_setSP(uint16_t);
extern uint32_t c_getEAX(void), c_getEBX(void), c_getEDX(void), c_getCR0(void);
extern void c_setEAX(uint32_t), c_setEBX(uint32_t), c_setCR0(uint32_t);
extern void c_setCR3(uint32_t);
extern uint32_t c_getCR3(void);
extern ULONG c_getEFLAGS(void);
extern void c_setEFLAGS(ULONG);
extern void c_setPE(int), c_setGDT_BASE_LIMIT(uint32_t, uint16_t);
extern void c_setCPL(int), c_setEIP(uint32_t);
extern uint32_t c_getEIP(void);
extern int c_getAC(void), c_getET(void), c_getNE(void), c_getWP(void);
extern int c_getAM(void), c_getNW(void), c_getCD(void);
extern void c_setAC(int), c_setET(int), c_setNE(int), c_setWP(int);
extern void c_setAM(int), c_setNW(int), c_setCD(int);
extern uint32_t c_getECX(void);
extern void cassette_io(void);
extern unsigned char *c_GetPhyAdd(uint32_t);

enum {
    MVDM_HOST_CCPU386_TEST_INSTRUCTION_ADDRESS = 0x1000,
    MVDM_HOST_CCPU386_TEST_DATA_ADDRESS = 0x2000,
    MVDM_HOST_CCPU386_TEST_GDT_ADDRESS = 0x4000,
    MVDM_HOST_CCPU386_TEST_ARITHMETIC_FLAGS = 0x8d5,
    MVDM_HOST_CCPU386_TEST_AC = 0x00040000,
    MVDM_HOST_CCPU386_TEST_WP = 0x00010000,
    MVDM_HOST_CCPU386_TEST_NE = 0x00000020
};
#define MVDM_HOST_CCPU386_TEST_CACHE_DISABLE_BITS UINT32_C(0x60000000)
#define MVDM_HOST_CCPU386_TEST_PAGING_PROTECTED_MODE UINT32_C(0x80000001)

static unsigned mvdm_host_ccpu386_test_fault_count, mvdm_host_ccpu386_test_fault_length;

/* Observe the existing CPU fault boundary; the original decoder and privilege
 * checks run first. Continue at the fixture's stop BOP, without emulating it. */
BOOL host_exint_hook(IS32 vector, IS32 error)
{
    if (!mvdm_host_ccpu386_test_fault_length || mvdm_host_ccpu386_test_fault_count || vector != 13 || error != 0 ||
        c_getEIP() != MVDM_HOST_CCPU386_TEST_INSTRUCTION_ADDRESS) {
        fprintf(stderr, "Unexpected CPU fault %ld/%ld at %08x\n", vector, error, c_getEIP());
        ExitProcess(20);
    }
    ++mvdm_host_ccpu386_test_fault_count;
    c_setEIP(MVDM_HOST_CCPU386_TEST_INSTRUCTION_ADDRESS + mvdm_host_ccpu386_test_fault_length);
    return TRUE;
}

static int mvdm_host_ccpu386_test_check_register_accessors(void)
{
    static const struct { int (*get)(void); void (*set)(int); uint32_t bit; } fields[] = {
        {c_getNE,c_setNE,0x20}, {c_getWP,c_setWP,MVDM_HOST_CCPU386_TEST_WP}, {c_getAM,c_setAM,0x40000},
        {c_getNW,c_setNW,0x20000000}, {c_getCD,c_setCD,0x40000000}
    };
    uint32_t saved = c_getCR0();
    unsigned i, value;
    int et = c_getET();
    for (i = 0; i < ARRAYSIZE(fields); ++i)
        for (value = 0; value != 2; ++value) {
            uint32_t before = c_getCR0();
            fields[i].set(value);
            if (fields[i].get() != (int)value ||
                c_getCR0() != ((before & ~fields[i].bit) | (value ? fields[i].bit : 0)))
                return 0;
        }
    c_setCR0(saved);
    c_setET(!et);
    if (c_getET() != et) return 0;
    c_setAC(1);
    if (!c_getAC() || !(c_getEFLAGS() & MVDM_HOST_CCPU386_TEST_AC)) return 0;
    c_setAC(0);
    return !c_getAC() && !(c_getEFLAGS() & MVDM_HOST_CCPU386_TEST_AC);
}

static int mvdm_host_ccpu386_test_check_privileged_instructions(void)
{
    static const unsigned char gdt[] = {
        0,0,0,0,0,0,0,0,
        0xff,0xff,0,0,0x0f,0xfa,0,0, /* Ring 3 code at F0000. */
        0xff,0xff,0,0,0,0xf2,0,0     /* Ring 3 data/stack. */
    };
    static const struct { unsigned char code[5]; unsigned length; } instructions[] = {
        {{0x0f,0x08},2}, {{0x0f,0x09},2}, {{0x0f,0x01,0x3e,0,0x20},5}
    };
    unsigned i;
    CopyMemory(c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_GDT_ADDRESS), gdt, sizeof(gdt));
    c_setGDT_BASE_LIMIT(MVDM_HOST_CCPU386_TEST_GDT_ADDRESS, sizeof(gdt) - 1);
    c_setPE(1);
    c_setCPL(3);
    c_setCS(11);
    c_setSS(19);
    c_setDS(19);
    for (i = 0; i < ARRAYSIZE(instructions); ++i) {
        unsigned char *code = c_GetPhyAdd(0xf0000 + MVDM_HOST_CCPU386_TEST_INSTRUCTION_ADDRESS);
        mvdm_host_ccpu386_test_fault_count = 0;
        mvdm_host_ccpu386_test_fault_length = instructions[i].length;
        CopyMemory(code, instructions[i].code, mvdm_host_ccpu386_test_fault_length);
        code[mvdm_host_ccpu386_test_fault_length] = 0xd6;
        code[mvdm_host_ccpu386_test_fault_length + 1] = 0xfe;
        c_setEFLAGS(2);
        c_setEAX(0x12345678);
        c_setIP(MVDM_HOST_CCPU386_TEST_INSTRUCTION_ADDRESS);
        c_cpu_simulate();
        if (mvdm_host_ccpu386_test_fault_count != 1 || c_getEAX() != 0x12345678) return 0;
    }
    mvdm_host_ccpu386_test_fault_length = 0;
    c_setPE(0);
    c_setCPL(0);
    c_setCS(0);
    c_setSS(0);
    c_setDS(0);
    return 1;
}

typedef struct {
    const char *name;
    unsigned char code[8];
    unsigned length;
    uint32_t eax, ebx, data;
    uint32_t expected_eax, expected_ebx, expected_data, expected_flags;
} mvdm_host_ccpu386_test_instruction_case;

static const mvdm_host_ccpu386_test_instruction_case mvdm_host_ccpu386_test_cases[] = {
    {"BSWAP 32", {0x66,0x0f,0xc8}, 3,
        0x12345678,0,0, 0x78563412,0,0,0x01},
    {"BSWAP 16 mirror", {0x0f,0xc8}, 2,
        0x12345678,0,0, 0x12343412,0,0,0x01},
    {"XADD byte", {0x0f,0xc0,0xd8}, 3,
        0x123456ff,0x65432101,0, 0x12345600,0x654321ff,0,0x55},
    {"XADD word memory", {0x0f,0xc1,0x06,0x00,0x20}, 5,
        0x12340001,0,0xaabb7fff, 0x12347fff,0,0xaabb8000,0x894},
    {"XADD dword", {0x66,0x0f,0xc1,0xd8}, 4,
        0xffffffff,1,0, 0,0xffffffff,0,0x55},
    {"XADD same byte", {0x0f,0xc0,0xc0}, 3,
        0x12345601,0,0, 0x12345602,0,0,0},
    {"XADD same word", {0x0f,0xc1,0xc0}, 3,
        0x12340001,0,0, 0x12340002,0,0,0},
    {"XADD same dword", {0x66,0x0f,0xc1,0xc0}, 4,
        1,0,0, 2,0,0,0},
    {"CMPXCHG byte equal", {0x0f,0xb0,0xdf}, 3,
        0x12345644,0x87654492,0, 0x12345644,0x87659292,0,0x44},
    {"CMPXCHG byte unequal", {0x0f,0xb0,0xdf}, 3,
        0x12345601,0x87650292,0, 0x12345602,0x87650292,0,0x95},
    {"CMPXCHG word memory equal", {0x0f,0xb1,0x1e,0x00,0x20}, 5,
        0x12345678,0x1234abcd,0xaabb5678, 0x12345678,0x1234abcd,0xaabbabcd,0x44},
    {"CMPXCHG word memory unequal", {0x0f,0xb1,0x1e,0x00,0x20}, 5,
        0x12340001,0x1234abcd,0xaabb0002, 0x12340002,0x1234abcd,0xaabb0002,0x95},
    {"CMPXCHG dword equal", {0x66,0x0f,0xb1,0x1e,0x00,0x20}, 6,
        0x12345678,0x87654321,0x12345678, 0x12345678,0x87654321,0x87654321,0x44},
    {"CMPXCHG dword unequal", {0x66,0x0f,0xb1,0x1e,0x00,0x20}, 6,
        1,9,2, 2,9,2,0x95},
    {"INVD", {0x0f,0x08}, 2, 1,2,3, 1,2,3,0x01},
    {"WBINVD", {0x0f,0x09}, 2, 1,2,3, 1,2,3,0x01},
    {"INVLPG", {0x0f,0x01,0x3e,0x00,0x20}, 5, 1,2,3, 1,2,3,0x01},
    {"PUSHFD and POP EAX", {0x66,0x9c,0x66,0x58}, 4,
        0,0,0, MVDM_HOST_CCPU386_TEST_AC | 3,0,0,0x01}
};

static int mvdm_host_ccpu386_test_check_write_protection_change(void)
{
    enum {
        MVDM_HOST_CCPU386_TEST_DIRECTORY = 0x5000, MVDM_HOST_CCPU386_TEST_TABLE = 0x6000, MVDM_HOST_CCPU386_TEST_LINEAR = 0x9000, MVDM_HOST_CCPU386_TEST_FRAME = 0x7000,
        MVDM_HOST_CCPU386_TEST_PRESENT = 1, MVDM_HOST_CCPU386_TEST_USER = 4
    };
    uint32_t original_cr0 = c_getCR0();
    uint32_t pde = MVDM_HOST_CCPU386_TEST_TABLE | MVDM_HOST_CCPU386_TEST_PRESENT | MVDM_HOST_CCPU386_TEST_USER;
    uint32_t pte = MVDM_HOST_CCPU386_TEST_FRAME | MVDM_HOST_CCPU386_TEST_PRESENT | MVDM_HOST_CCPU386_TEST_USER;
    PHY_ADDR physical = 0;
    int passed;

    CopyMemory(c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_DIRECTORY), &pde, sizeof(pde));
    CopyMemory(c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_TABLE + (MVDM_HOST_CCPU386_TEST_LINEAR >> 12) * sizeof(pte)), &pte, sizeof(pte));
    c_setCR3(MVDM_HOST_CCPU386_TEST_DIRECTORY);
    c_setCR0((original_cr0 & ~MVDM_HOST_CCPU386_TEST_WP) | MVDM_HOST_CCPU386_TEST_PAGING_PROTECTED_MODE);
    if (lin2phy(MVDM_HOST_CCPU386_TEST_LINEAR, PG_S | PG_W) != MVDM_HOST_CCPU386_TEST_FRAME) {
        c_setCR0(original_cr0);
        return 0;
    }

    /* Change permissions through the same CR0 owner as a guest MOV CR0. */
    c_setCR0(c_getCR0() | MVDM_HOST_CCPU386_TEST_WP);
    passed = !xtrn2phy(MVDM_HOST_CCPU386_TEST_LINEAR, PG_S | PG_W, &physical) &&
        lin2phy(MVDM_HOST_CCPU386_TEST_LINEAR, PG_S | PG_R) == MVDM_HOST_CCPU386_TEST_FRAME &&
        !xtrn2phy(MVDM_HOST_CCPU386_TEST_LINEAR, PG_S | PG_W, &physical);
    c_setCR0(c_getCR0() & ~MVDM_HOST_CCPU386_TEST_WP);
    passed = passed && lin2phy(MVDM_HOST_CCPU386_TEST_LINEAR, PG_S | PG_W) == MVDM_HOST_CCPU386_TEST_FRAME;
    c_setCR0(original_cr0);
    return passed;
}

static int mvdm_host_ccpu386_test_exercise_cpu(void)
{
    const unsigned char gdt[] = {
        0,0,0,0,0,0,0,0,           /* Null descriptor. */
        0xff,0xff,0,0,0,0x92,0,0, /* Present ring-0 data, not accessed. */
        0xff,0xff,0,0,0,0x9a,0,0, /* Code, not accessed. */
        0xff,0xff,0,0,0,0x92,0,0  /* Stack, not accessed. */
    };
    unsigned index, failures = 0;
    uint32_t reset_cr0;
    if (c_getEDX() != 0xe401 || (c_getEFLAGS() & MVDM_HOST_CCPU386_TEST_AC)) {
        fprintf(stderr, "Reset EDX=%08x EFLAGS=%08lx\n", c_getEDX(), c_getEFLAGS());
        return 1;
    }
    reset_cr0 = c_getCR0();
    if ((reset_cr0 & MVDM_HOST_CCPU386_TEST_CACHE_DISABLE_BITS) != MVDM_HOST_CCPU386_TEST_CACHE_DISABLE_BITS)
        return 2;
    c_setCR0(reset_cr0 | MVDM_HOST_CCPU386_TEST_WP | MVDM_HOST_CCPU386_TEST_NE);
    if ((c_getCR0() & (MVDM_HOST_CCPU386_TEST_WP | MVDM_HOST_CCPU386_TEST_NE)) != (MVDM_HOST_CCPU386_TEST_WP | MVDM_HOST_CCPU386_TEST_NE))
        return 3;
    c_setCR0(reset_cr0);
    if (c_getCR0() != reset_cr0)
        return 4;
    c_setCR3(0x12345fff);
    if (c_getCR3() != 0x12345018) {
        fprintf(stderr, "CR3 reserved-bit mask: %08x\n", c_getCR3());
        return 10;
    }
    c_setCR3(0);
    if (!mvdm_host_ccpu386_test_check_register_accessors()) return 12;

    c_setCS(0);
    c_setDS(0);
    c_setSS(0);
    for (index = 0; index < ARRAYSIZE(mvdm_host_ccpu386_test_cases); ++index) {
        const mvdm_host_ccpu386_test_instruction_case *item = &mvdm_host_ccpu386_test_cases[index];
        unsigned char *code = c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_INSTRUCTION_ADDRESS);
        unsigned char *data = c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_DATA_ADDRESS);
        uint32_t actual_data;
        CopyMemory(code, item->code, item->length);
        code[item->length] = 0xd6; /* Original direct unsimulate BOP. */
        code[item->length + 1] = 0xfe;
        CopyMemory(data, &item->data, sizeof(item->data));
        c_setEAX(item->eax);
        c_setEBX(item->ebx);
        c_setEFLAGS(MVDM_HOST_CCPU386_TEST_AC | 3);
        c_setSP(0x3000);
        c_setIP(MVDM_HOST_CCPU386_TEST_INSTRUCTION_ADDRESS);
        c_cpu_simulate();
        CopyMemory(&actual_data, data, sizeof(actual_data));
        if (c_getEAX() != item->expected_eax || c_getEBX() != item->expected_ebx ||
            actual_data != item->expected_data ||
            (c_getEFLAGS() & (MVDM_HOST_CCPU386_TEST_AC | MVDM_HOST_CCPU386_TEST_ARITHMETIC_FLAGS)) != (MVDM_HOST_CCPU386_TEST_AC | item->expected_flags)) {
            fprintf(stderr, "%s: EAX=%08x EBX=%08x memory=%08x flags=%08lx\n",
                item->name, c_getEAX(), c_getEBX(), actual_data, c_getEFLAGS());
            ++failures;
        }
    }
    if (failures) return 5;
    {
        const unsigned char flags_code[] = {0x66,0x50,0x66,0x9d,0x66,0x9c,0x66,0x58,0xd6,0xfe};
        unsigned setting;
        CopyMemory(c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_INSTRUCTION_ADDRESS), flags_code, sizeof(flags_code));
        for (setting = 0; setting != 2; ++setting) {
            uint32_t wanted = 2 | (setting ? MVDM_HOST_CCPU386_TEST_AC : 0);
            c_setEAX(wanted);
            c_setSP(0x3000);
            c_setIP(MVDM_HOST_CCPU386_TEST_INSTRUCTION_ADDRESS);
            c_cpu_simulate();
            if (c_getEAX() != wanted || (c_getEFLAGS() & MVDM_HOST_CCPU386_TEST_AC) != (wanted & MVDM_HOST_CCPU386_TEST_AC)) {
                fprintf(stderr, "POPFD/PUSHFD AC: %08x/%08lx\n", c_getEAX(), c_getEFLAGS());
                return 11;
            }
        }
    }
    c_setEAX(0xc900);
    c_setEFLAGS(3);
    cassette_io();
    if ((c_getEAX() & 0xff00) != 0 || (c_getECX() & 0xffff) != 0xe401 ||
        (c_getEFLAGS() & 1) != 0)
        return 6;

    CopyMemory(c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_GDT_ADDRESS), gdt, sizeof(gdt));
    c_setGDT_BASE_LIMIT(MVDM_HOST_CCPU386_TEST_GDT_ADDRESS, sizeof(gdt) - 1);
    c_setPE(1);
    c_setCS(16);
    c_setSS(24);
    c_setDS(8);
    if (*c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_GDT_ADDRESS + 13) != 0x93 ||
        *c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_GDT_ADDRESS + 21) != 0x9b ||
        *c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_GDT_ADDRESS + 29) != 0x93)
        return 7;
    c_setCS(16);
    c_setSS(24);
    c_setDS(8);
    if (*c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_GDT_ADDRESS + 13) != 0x93 ||
        *c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_GDT_ADDRESS + 21) != 0x9b ||
        *c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_GDT_ADDRESS + 29) != 0x93)
        return 8;
    {
        /* Reloading already-accessed descriptors must not attempt a write.
         * Make their page read-only with WP enabled, and inspect its dirty bit. */
        uint32_t MVDM_HOST_CCPU386_TEST_DIRECTORY = 0x5000, MVDM_HOST_CCPU386_TEST_TABLE = 0x6000, entry = MVDM_HOST_CCPU386_TEST_TABLE | 7;
        uint32_t saved_cr0 = c_getCR0();
        unsigned page;
        ZeroMemory(c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_DIRECTORY), 0x2000);
        CopyMemory(c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_DIRECTORY), &entry, sizeof(entry));
        for (page = 0; page < 64; ++page) {
            entry = (page << 12) | (page == (MVDM_HOST_CCPU386_TEST_GDT_ADDRESS >> 12) ? 5 : 7);
            CopyMemory(c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_TABLE + page * 4), &entry, sizeof(entry));
        }
        c_setCR3(MVDM_HOST_CCPU386_TEST_DIRECTORY);
        c_setCR0(saved_cr0 | MVDM_HOST_CCPU386_TEST_PAGING_PROTECTED_MODE | MVDM_HOST_CCPU386_TEST_WP);
        c_setCS(16);
        c_setSS(24);
        c_setDS(8);
        CopyMemory(&entry, c_GetPhyAdd(MVDM_HOST_CCPU386_TEST_TABLE + (MVDM_HOST_CCPU386_TEST_GDT_ADDRESS >> 12) * 4), sizeof(entry));
        c_setCR0(saved_cr0);
        if (entry & 0x40) return 14;
    }
    c_setPE(0);
    c_setCS(0);
    c_setSS(0);
    c_setDS(0);
    if (!mvdm_host_ccpu386_test_check_write_protection_change()) {
        fprintf(stderr, "Supervisor write translation did not follow MOV CR0.WP\n");
        return 9;
    }
    if (!mvdm_host_ccpu386_test_check_privileged_instructions()) return 13;
    fprintf(stdout, "CCPU_SPC486_PASS instructions=%u reset=1 cr0=1 bios=1 segment=1 wp_transition=1\n", index);
    fprintf(stdout, "CCPU_SPC486_CONTROL_PASS cr3=1 ac_roundtrip=2 segment_registers=3\n");
    fprintf(stdout, "CCPU_SPC486_BOUNDARY_PASS accessors=7 privileged_denials=3\n");
    return 0;
}

int main(void)
{
    ntvdm_exe_session owner;
    int result;

    ntvdm_exe_session_initialize(&owner, 486);
    if (!ntvdm_exe_session_activate(&owner) || !ntvdm_exe_session_thread_bind(&owner) ||
        setup_global_data_ptr() == NULL)
        return 1;
    sas_init(0x00200000);
    if (!ntvdm_exe_session_guest_memory_begin(&owner)) {
        sas_term();
        return 2;
    }
    setup_vga_globals();
    c_cpu_init();

    result = mvdm_host_ccpu386_test_exercise_cpu();
    ntvdm_exe_session_guest_memory_end(&owner);
    if (!session_thread_unbind(&owner) || !ntvdm_exe_session_dispose_with_reason(&owner,NULL,NULL))
        result = 5;
    sas_term();
    if (result)
        fprintf(stderr, "SPC486 fixture returned %d\n", result);
    return result;
}
