#include <stdint.h>
#include <stdio.h>
#include <windows.h>

#include <insignia.h>
#include <host_def.h>
#include <xt.h>
#include <c_page.h>
#include <c_tlb.h>
#include "ntvdm-exe/session/session.h"
#include "ntvdm-exe/softpc/include/mvdm_softpc_guest_memory.h"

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
extern ULONG c_getEFLAGS(void);
extern void c_setEFLAGS(ULONG);
extern void c_setPE(int), c_setGDT_BASE_LIMIT(uint32_t, uint16_t);
extern uint32_t c_getECX(void);
extern void cassette_io(void);
extern unsigned char *c_GetPhyAdd(uint32_t);

enum {
    instruction_address = 0x1000,
    data_address = 0x2000,
    gdt_address = 0x4000,
    arithmetic_flags = 0x8d5,
    ac = 0x00040000,
    wp = 0x00010000,
    ne = 0x00000020
};
#define CACHE_DISABLE_BITS UINT32_C(0x60000000)
#define PAGING_PROTECTED_MODE UINT32_C(0x80000001)

typedef struct {
    const char *name;
    unsigned char code[8];
    unsigned length;
    uint32_t eax, ebx, data;
    uint32_t expected_eax, expected_ebx, expected_data, expected_flags;
} instruction_case;

static const instruction_case cases[] = {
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
        0,0,0, ac | 3,0,0,0x01}
};

static int check_write_protection_change(void)
{
    enum {
        directory = 0x5000, table = 0x6000, linear = 0x9000, frame = 0x7000,
        present = 1, user = 4
    };
    uint32_t original_cr0 = c_getCR0();
    uint32_t pde = table | present | user;
    uint32_t pte = frame | present | user;
    PHY_ADDR physical = 0;
    int passed;

    CopyMemory(c_GetPhyAdd(directory), &pde, sizeof(pde));
    CopyMemory(c_GetPhyAdd(table + (linear >> 12) * sizeof(pte)), &pte, sizeof(pte));
    c_setCR3(directory);
    c_setCR0((original_cr0 & ~wp) | PAGING_PROTECTED_MODE);
    if (lin2phy(linear, PG_S | PG_W) != frame) {
        c_setCR0(original_cr0);
        return 0;
    }

    /* Change permissions through the same CR0 owner as a guest MOV CR0. */
    c_setCR0(c_getCR0() | wp);
    passed = !xtrn2phy(linear, PG_S | PG_W, &physical) &&
        lin2phy(linear, PG_S | PG_R) == frame &&
        !xtrn2phy(linear, PG_S | PG_W, &physical);
    c_setCR0(c_getCR0() & ~wp);
    passed = passed && lin2phy(linear, PG_S | PG_W) == frame;
    c_setCR0(original_cr0);
    return passed;
}

static int exercise_cpu(void)
{
    const unsigned char gdt[] = {
        0,0,0,0,0,0,0,0,           /* Null descriptor. */
        0xff,0xff,0,0,0,0x92,0,0  /* Present ring-0 data, not accessed. */
    };
    unsigned index, failures = 0;
    uint32_t reset_cr0;
    if (c_getEDX() != 0xe401 || (c_getEFLAGS() & ac)) {
        fprintf(stderr, "Reset EDX=%08x EFLAGS=%08lx\n", c_getEDX(), c_getEFLAGS());
        return 1;
    }
    reset_cr0 = c_getCR0();
    if ((reset_cr0 & CACHE_DISABLE_BITS) != CACHE_DISABLE_BITS)
        return 2;
    c_setCR0(reset_cr0 | wp | ne);
    if ((c_getCR0() & (wp | ne)) != (wp | ne))
        return 3;
    c_setCR0(reset_cr0);
    if (c_getCR0() != reset_cr0)
        return 4;

    c_setCS(0);
    c_setDS(0);
    c_setSS(0);
    for (index = 0; index < ARRAYSIZE(cases); ++index) {
        const instruction_case *item = &cases[index];
        unsigned char *code = c_GetPhyAdd(instruction_address);
        unsigned char *data = c_GetPhyAdd(data_address);
        uint32_t actual_data;
        CopyMemory(code, item->code, item->length);
        code[item->length] = 0xd6; /* Original direct unsimulate BOP. */
        code[item->length + 1] = 0xfe;
        CopyMemory(data, &item->data, sizeof(item->data));
        c_setEAX(item->eax);
        c_setEBX(item->ebx);
        c_setEFLAGS(ac | 3);
        c_setSP(0x3000);
        c_setIP(instruction_address);
        c_cpu_simulate();
        CopyMemory(&actual_data, data, sizeof(actual_data));
        if (c_getEAX() != item->expected_eax || c_getEBX() != item->expected_ebx ||
            actual_data != item->expected_data ||
            (c_getEFLAGS() & (ac | arithmetic_flags)) != (ac | item->expected_flags)) {
            fprintf(stderr, "%s: EAX=%08x EBX=%08x memory=%08x flags=%08lx\n",
                item->name, c_getEAX(), c_getEBX(), actual_data, c_getEFLAGS());
            ++failures;
        }
    }
    if (failures) return 5;
    c_setEAX(0xc900);
    c_setEFLAGS(3);
    cassette_io();
    if ((c_getEAX() & 0xff00) != 0 || (c_getECX() & 0xffff) != 0xe401 ||
        (c_getEFLAGS() & 1) != 0)
        return 6;

    CopyMemory(c_GetPhyAdd(gdt_address), gdt, sizeof(gdt));
    c_setGDT_BASE_LIMIT(gdt_address, sizeof(gdt) - 1);
    c_setPE(1);
    c_setDS(8);
    if (*c_GetPhyAdd(gdt_address + 13) != 0x93)
        return 7;
    c_setDS(8);
    if (*c_GetPhyAdd(gdt_address + 13) != 0x93)
        return 8;
    c_setPE(0);
    c_setDS(0);
    if (!check_write_protection_change()) {
        fprintf(stderr, "Supervisor write translation did not follow MOV CR0.WP\n");
        return 9;
    }
    fprintf(stdout, "CCPU_SPC486_PASS instructions=%u reset=1 cr0=1 bios=1 segment=1 wp_transition=1\n", index);
    return 0;
}

int main(void)
{
    session owner;
    int result;

    session_initialize(&owner, 486);
    if (!session_activate(&owner) || !session_thread_bind(&owner) ||
        setup_global_data_ptr() == NULL)
        return 1;
    sas_init(0x00200000);
    if (!mvdm_softpc_guest_memory_begin(&owner)) {
        sas_term();
        return 2;
    }
    setup_vga_globals();
    c_cpu_init();

    result = exercise_cpu();
    mvdm_softpc_guest_memory_end(&owner);
    if (!session_thread_unbind(&owner) || !session_dispose(&owner))
        result = 5;
    sas_term();
    if (result)
        fprintf(stderr, "SPC486 fixture returned %d\n", result);
    return result;
}
