/* Actual CCPU/SAS BIOS access paths with synthetic page tables.
 * No replacement paging, TLB, physical memory or BIOS implementation. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <windows.h>
#include "non-mvdm/public/sdk/inc/nt_vdd.h"
#include "ntvdm-exe/session/session.h"
#include "compat/include/physical_mapping_host.h"
#include "insignia.h"
#include "sas.h"
extern void c_sas_connect_memory(IU32, IU32, SAS_MEM_TYPE);
extern SAS_MEM_TYPE c_sas_memory_type(IU32);
extern void c_sas_enable_20_bit_wrapping(void);
extern uint8_t *c_GetPhyAdd(uint32_t);
extern LONG VdmAddVirtualMemory(ULONG, ULONG, PULONG);
extern LONG VdmRemoveVirtualMemory(ULONG);
extern void sas_init(uint32_t), sas_term(void), c_cpu_init(void);
extern void c_setPE(int), c_setPG(int), c_setVM(int), c_setCPL(uint32_t), c_setCR3(uint32_t);
extern void c_setGDT_BASE_LIMIT(uint32_t, unsigned short);
extern unsigned char *Sim32pGetVDMPointer(uint32_t, unsigned char);
extern BOOL ntvdm_dpmi_initialize(void);
extern void disk_io(void);
extern void c_setAH(unsigned char), c_setDL(unsigned char);
extern unsigned short c_getCX(void), c_getDX(void);
extern unsigned char c_getAH(void);
extern void phy_w16(uint32_t, uint16_t);
extern void phy_w32(uint32_t, uint32_t);
extern unsigned char phy_r8(uint32_t);
extern unsigned short phy_r16(uint32_t);
extern void c_sas_disable_20_bit_wrapping(void);
extern uint32_t phy_r32(uint32_t), c_sas_dw_at(uint32_t);
extern unsigned short c_sas_w_at(uint32_t);
extern unsigned char c_sas_hw_at(uint32_t);
extern void c_sas_store(uint32_t, unsigned char), c_sas_storew(uint32_t, unsigned short);
extern void c_sas_storedw(uint32_t, uint32_t);
extern int mvdm_softpc_guest_memory_begin(session *);
extern void mvdm_softpc_guest_memory_end(session *);
static unsigned cases, failures;
static void check(int ok, const char *name, unsigned width, unsigned cpl, unsigned flags)
{
    ++cases;
    if (!ok) {
        ++failures;
        fprintf(stderr, "FAIL %s width=%u CPL=%u PTE=%x\n", name, width, cpl, flags);
    }
}
static void prepare(unsigned cpl, unsigned flags)
{
    c_cpu_init();
    c_setPG(0); c_setPE(1); c_setVM(0);
    /* 386 combines U/S with OR, so let the PTE select user access. */
    phy_w32(0x1000, 0x2003);
    phy_w32(0x2010, 0x30000 | flags);
    phy_w32(0x30000, 0xa1b2c3d4);
    c_setCR3(0x1000); c_setCPL(cpl); c_setPG(1);
}
static void check_debug_context(void)
{
    extern void ccpu_apply_debug_context(const uint32_t *);
    extern void ccpu_capture_debug_context(uint32_t *, BOOL *);
    extern uint32_t CCPU_DR[8], nr_inst_break, nr_data_break;
    extern BOOL debug_exception_pending;
    const uint32_t input[6] = {0x100, 0x200, 0x300, 0x400, 0xffffffff, 0x0010fc55};
    const uint32_t disabled[6] = {0};
    uint32_t output[8] = {1, 0, 0, 0, 0, 0, 0, 2};
    BOOL pending = FALSE;
    CCPU_DR[4] = 4;
    CCPU_DR[5] = 5;
    debug_exception_pending = TRUE;
    ccpu_apply_debug_context(input);
    ccpu_capture_debug_context(output + 1, &pending);
    check(pending && output[0] == 1 && output[7] == 2 &&
        !memcmp(output + 1, input, 4 * sizeof(*input)) &&
        output[5] == 0xe00f && output[6] == 0x00100055 &&
        CCPU_DR[4] == 4 && CCPU_DR[5] == 5, "debug-six-slots", 4, 0, 0);
    check(nr_inst_break == 3 && nr_data_break == 1, "debug-enable", 4, 0, 0);
    debug_exception_pending = FALSE;
    CCPU_DR[4] = CCPU_DR[5] = 0;
    ccpu_apply_debug_context(disabled);
    ccpu_capture_debug_context(output + 1, &pending);
    check(!pending && !nr_inst_break && !nr_data_break &&
        !memcmp(output + 1, disabled, sizeof(disabled)), "debug-disable", 4, 0, 0);
}

static void physical_words(void)
{
    const uint32_t value = 0x4123abfe;
    SAS_MEM_TYPE top = c_sas_memory_type(0xff000);
    uint8_t *ram = c_GetPhyAdd(0);
    ULONG base = 0;
    unsigned i, j;
    LONG status;
    uint8_t *pages;
    uint16_t vector0 = phy_r16(0);
    uint8_t vectors[4], reset[2];
    memcpy(vectors, ram + 0x80, 4);
    memcpy(reset, ram + 0xffffe, 2);

    c_sas_connect_memory(0xff000, 0xfffff, SAS_RAM);
    c_sas_enable_20_bit_wrapping();
    ram[0x81] = 0xe1;
    ram[0x82] = 0x7b;
    check(phy_r16(0x100081) == 0x7be1, "word-a20-alias", 2, 0, 0);
    phy_w16(0x100081, 0x9245);
    check(ram[0x81] == 0x45 && ram[0x82] == 0x92, "word-a20-store", 2, 0, 0);
    phy_w32(0x100080, value);
    check(!memcmp(ram + 0x80, &value, 4), "dword-a20-store", 4, 0, 0);
    check(phy_r32(0x80) == value && phy_r32(0x100080) == value, "dword-a20-alias", 4, 0, 0);
    phy_w32(0xffffe, value);
    check(phy_r16(0xffffe) == 0xabfe && phy_r16(0) == 0x4123 &&
        phy_r32(0xffffe) == value, "dword-a20-split", 4, 0, 0);
    c_sas_disable_20_bit_wrapping();
    phy_w16(0x100081, 0x1794);
    check(!memcmp(ram + 0x80, &value, 4) && ram[0x100081] == 0x94 &&
        ram[0x100082] == 0x17, "word-a20-distinct", 2, 0, 0);
    memcpy(ram, &vector0, 2);
    memcpy(ram + 0x80, vectors, 4);
    memcpy(ram + 0xffffe, reset, 2);
    c_sas_connect_memory(0xff000, 0xfffff, top);

    phy_w32(0x17ffe, 0x66778899);
    c_sas_connect_memory(0x18000, 0x18fff, SAS_ROM);
    phy_w32(0x17ffe, value);
    check(phy_r32(0x17ffe) == 0x6677abfe, "dword-ram-rom", 4, 0, 0);
    check(phy_r16(0x17fff) == 0x77ab, "word-ram-rom", 2, 0, 0);
    memset(ram + 0x18010, 0x55, 4);
    phy_w16(0x18011, 0x7865);
    phy_w32(0x18010, value);
    check(phy_r32(0x18010) == 0x55555555, "dword-rom", 4, 0, 0);
    check(phy_r16(0x18011) == 0x5555, "word-rom", 2, 0, 0);
    c_sas_connect_memory(0x18000, 0x18fff, SAS_INACCESSIBLE);
    phy_w16(0x18011, 0x7654);
    phy_w32(0x18010, value);
    check(phy_r16(0x18011) == 0xffff && phy_r32(0x18010) == 0xffffffff &&
        phy_r32(0x17ffe) == 0xffffabfe, "inaccessible-read", 4, 0, 0);
    check(!memcmp(ram + 0x18010, "UUUU", 4), "protected-bytes", 4, 0, 0);
    c_sas_connect_memory(0x18000, 0x18fff, SAS_RAM);

    /* Reverse two mapped pages so a single host copy across the guest
     * boundary cannot accidentally pass. Keep a third, unmapped host
     * page behind the first guest page to catch a misplaced write. */
    pages = VirtualAlloc(NULL, 12288, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    check(pages != NULL, "dword-allocate", 4, 0, 0);
    if (!pages) return;
    status = VdmAddVirtualMemory((ULONG)(uintptr_t)pages, 8192, &base);
    check(status == 0, "dword-map", 4, 0, 0);
    if (!status) {
        VdmSetPhysRecStructs((ULONG)(uintptr_t)(pages + 4096), base, 4096);
        VdmSetPhysRecStructs((ULONG)(uintptr_t)pages, base + 4096, 4096);
        for (i = 4089; i <= 4096; ++i) {
            uint32_t v = value + i;
            memset(pages, 0x55, 12288);
            pages[i ^ 4096] = (uint8_t)v;
            pages[(i + 1) ^ 4096] = (uint8_t)(v >> 8);
            check(phy_r16(base + i) == (uint16_t)v, "word-read", 2, 0, i);
            pages[(i + 1) ^ 4096] ^= 1;
            check(phy_r16(base + i) == (uint16_t)(v ^ 0x100), "word-refresh", 2, 0, i);
            phy_w16(base + i, 0x9234);
            check(pages[i ^ 4096] == 0x34 && pages[(i + 1) ^ 4096] == 0x92 &&
                pages[(i - 1) ^ 4096] == 0x55 && pages[(i + 2) ^ 4096] == 0x55 &&
                pages[8192] == 0x55, "word-bytes", 2, 0, i);
            phy_w32(base + i, v);
            check(pages[(i - 1) ^ 4096] == 0x55 && pages[(i + 4) ^ 4096] == 0x55 &&
                pages[8192] == 0x55, "dword-neighbours", 4, 0, i);
            for (j = 0; j < 4; ++j)
                check(pages[(i + j) ^ 4096] == (uint8_t)(v >> (8 * j)), "dword-bytes", 4, 0, i);
            pages[i ^ 4096] ^= 1;
            check(phy_r32(base + i) == (v ^ 1), "dword-read", 4, 0, i);
        }
        VdmSetPhysRecStructs((ULONG)(uintptr_t)pages, base, 8192);
        check(!VdmRemoveVirtualMemory(base), "dword-unmap", 4, 0, 0);
    }
    VirtualFree(pages, 0, MEM_RELEASE);
}

int main(void)
{
    session owner;
    unsigned width, cpl, flags;
    if (!ntvdm_dpmi_initialize()) return 2;
    session_initialize(&owner, 1);
    if (!session_activate(&owner) || !session_thread_bind(&owner)) return 2;
    check(VdmMapFlat(0x400, 1, VDM_V86) == NULL, "before-init", 0, 0, 0);
    sas_init(0x200000);
    if (!mvdm_softpc_guest_memory_begin(&owner)) return 3;
    physical_words();
    /* Real SAS physical reads: capacity is exclusive and A20 is enabled. */
    c_sas_disable_20_bit_wrapping();
    phy_w32(0x1ffffc, 0x12345678);
    check(phy_r8(0x1fffff) == 0x12, "physical-last-byte", 1, 0, 0);
    check(phy_r16(0x1ffffe) == 0x1234, "physical-last-word", 2, 0, 0);
    check(phy_r32(0x1ffffc) == 0x12345678, "physical-last-dword", 4, 0, 0);
    check(phy_r8(0x200000) == 0xfe, "physical-byte-outside", 1, 0, 0);
    check(phy_r32(0x1ffffe) == 0xfefe1234, "physical-dword-split", 4, 0, 0);
    check(phy_r16(0x1fffff) == 0xfefe, "physical-word-crosses-end", 2, 0, 0);
    {
        /* Model an odd SAS limit within the allocated final host page. */
        uint8_t *tail = c_GetPhyAdd(0x1ffff8);
        Length_of_M_area = 0x1ffffd;
        memset(tail, 0x55, 8);
        phy_w32(0x1ffff9, 0x12345678);
        check(phy_r32(0x1ffff9) == 0x12345678 && phy_r16(0x1ffffb) == 0x1234,
            "partial-last", 4, 0, 0);
        phy_w16(0x1ffffc, 0xabcd);
        check(phy_r16(0x1ffffc) == 0xfefe && phy_r32(0x1ffffa) == 0xfefe3456 &&
            !memcmp(tail, "U\x78\x56\x34\x12UUU", 8), "partial-split", 4, 0, 0);
        Length_of_M_area = 0x200000;
    }
    /* Catch an old wrapped guard dereference, rather than killing the suite. */
    __try {
        check(phy_r8(0xffffffffu) == 0xfe, "physical-byte-overflow", 1, 0, 0);
        check(phy_r16(0xfffffffeu) == 0xfefe, "physical-word-overflow", 2, 0, 0);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        check(0, "physical-overflow-fault", 0, 0, 0);
    }
    /* INT 13h AH=15 reads only a synthetic guest parameter block. */
    c_cpu_init(); c_setPG(0); c_setPE(0);
    check_debug_context();
    c_sas_storedw(0x30001, 0x12345678);
    c_sas_storew(0x30003, 0xabcd);
    check(c_sas_w_at(0x30003) == 0xabcd && c_sas_dw_at(0x30001) == 0xabcd5678 &&
        !memcmp(c_GetPhyAdd(0x30001), "\x78\x56\xcd\xab", 4), "unpaged-bytes", 4, 0, 0);
    phy_w32(0x104, 0x00008000); /* IVT 41 -> 0000:8000 */
    c_sas_storew(0x8000, 0x1235); c_sas_store(0x8002, 16);
    c_sas_store(0x800e, 63);
    c_setDL(0x80); c_setAH(0x15); disk_io();
    check((((uint32_t)c_getCX() << 16) | c_getDX()) == 0x1234u * 16u * 63u &&
        c_getAH() == 3, "disk-sector-count-16-bit-halves", 4, 0, 0);
    for (width = 1; width <= 4; width *= 2)
        for (cpl = 0; cpl <= 3; cpl += 3)
            for (flags = 1; flags <= 7; flags += 2) {
                uint32_t mask = width == 1 ? 0xff : width == 2 ? 0xffff : 0xffffffff;
                uint32_t actual;
                int allowed = !cpl || (flags & 6) == 6;
                prepare(cpl, flags);
                {
                    unsigned char *mapped = VdmMapFlat(0x400, 0, VDM_V86);
                    check(mapped && *mapped == 0xd4, "host-map-supervisor-read",
                        width, cpl, flags);
                }
                /* Read only permissions that are valid. The original unregistered
                 * PM fallback has no defined read value; do not bless that path. */
                if (!cpl || (flags & 4)) {
                    actual = width == 1 ? c_sas_hw_at(0x4000) :
                        width == 2 ? c_sas_w_at(0x4000) : c_sas_dw_at(0x4000);
                    check(actual == (0xa1b2c3d4 & mask), "read", width, cpl, flags);
                }
                prepare(cpl, flags);
                {
                    guest_memory_lease *lease = NULL;
                    uint8_t *bytes = NULL;
                    int ok = session_guest_memory_acquire(&owner, 0x4000, width,
                        GUEST_MEMORY_ACCESS_READ, &lease, &bytes);
                    check(ok == (!cpl || (flags & 4)), "lease-read", width, cpl, flags);
                    if (ok) (void)session_guest_memory_release(&owner, lease, 0);
                    lease = NULL; bytes = NULL;
                    ok = session_guest_memory_acquire(&owner, 0x4000, width,
                        GUEST_MEMORY_ACCESS_WRITE, &lease, &bytes);
                    /* Acquisition copies the readable bytes; write permission is
                     * checked on commit, not on acquiring the bounce buffer. */
                    if (ok) ok = session_guest_memory_release(&owner, lease, 1);
                    check(ok == allowed, "lease-write", width, cpl, flags);
                }
                prepare(cpl, flags);
                if (width == 1) c_sas_store(0x4000, 0x78);
                else if (width == 2) c_sas_storew(0x4000, 0x5678);
                else c_sas_storedw(0x4000, 0x12345678);
                memcpy(&actual, c_GetPhyAdd(0x30000), sizeof(actual));
                check(actual == (allowed ? ((0xa1b2c3d4 & ~mask) | (0x12345678 & mask))
                    : 0xa1b2c3d4), "write", width, cpl, flags);
                c_setPG(0);
            }
    {
        unsigned char *base = VdmMapFlat(0, 0, VDM_V86);
        prepare(0, 7);
        phy_w32(0x2000, 0x30007);
        check(VdmMapFlat(0, 0, VDM_V86) == base, "debugger-allocation-base", 0, 0, 7);
        check(VdmMapFlat(0x400, 0, VDM_V86) == base + 0x30000, "paged-map", 0, 0, 7);
        prepare(0, 7);
        phy_w32(0x2010, 0x1ff007);
        check(VdmMapFlat(0x400, 0xfff, VDM_V86) == base + 0x1fffff, "paged-last-byte", 1, 0, 7);
        prepare(0, 7);
        phy_w32(0x2010, 0x200007);
        check(VdmMapFlat(0x400, 0, VDM_V86) == NULL, "paged-outside-memory", 0, 0, 7);
    }
    prepare(3, 0);
    check(VdmMapFlat(0x400, 0, VDM_V86) == NULL,
        "unmapped-page-is-not-physical-zero", 0, 3, 0);
    c_setPG(0);
    check(VdmMapFlat(0, 0x200000, VDM_V86) == NULL, "outside-memory", 0, 0, 0);
    check(VdmMapFlat(0xffff, 0xfffffff0, VDM_V86) ==
        (unsigned char *)VdmMapFlat(0, 0, VDM_V86) + 0xfffe0,
        "original-32-bit-address-wrap", 0, 0, 0);
    c_setGDT_BASE_LIMIT(0x18000, 15);
    check(VdmMapFlat(0, 4, VDM_PM) == NULL, "null-selector-offset", 0, 0, 0);
    phy_w32(0x18008, 0x0000ffff);
    phy_w32(0x1800c, 0x00009203); /* 16-bit data, base 0x30000. */
    phy_w32(0x30004, 0x44332211);
    {
        unsigned char *flat = VdmMapFlat(8, 4, VDM_PM);
        unsigned char *short_form = Sim32pGetVDMPointer(0x00080004, TRUE);
        check(flat && flat == short_form && *flat == 0x11,
            "original-short-and-extended-conversion", 1, 0, 0);
        check(VdmMapFlat(0x10, 0, VDM_PM) == NULL, "selector-outside-gdt", 0, 0, 0);
    }
    /* Original descriptor base + ULONG offset wraps before paging. */
    phy_w32(0x18008, 0x0000ffff);
    phy_w32(0x1800c, 0xffcf92ff); /* base ffff0000, limit ffffffff. */
    check(VdmMapFlat(8, 0x10010, VDM_PM) ==
        (unsigned char *)VdmMapFlat(0, 0, VDM_V86) + 0x10,
        "original-protected-address-wrap", 0, 0, 0);
    phy_w32(0x1800c, 0x00009203); /* Restore base 30000, limit ffff. */
    /* Match FlushSelectorCache's eight-byte LDT publication. Exercise the
     * actual original zero/restore path, including a nonidentity page map. */
    phy_w32(0x30008, 0x88776655);
    check((VdmFlushCache)(8, 4, 8, VDM_PM) &&
        phy_r32(0x30004) == 0x44332211 && phy_r32(0x30008) == 0x88776655,
        "descriptor-flush-preserves-eight-bytes", 8, 0, 0);
    prepare(0, 7);
    phy_w32(0x30004, 0x88776655);
    check((VdmFlushCache)(0x400, 0, 8, VDM_V86) &&
        phy_r32(0x30000) == 0xa1b2c3d4 && phy_r32(0x30004) == 0x88776655,
        "paged-flush-preserves-eight-bytes", 8, 0, 7);
    c_setPG(0);
    mvdm_softpc_guest_memory_end(&owner);
    sas_term();
    check(VdmMapFlat(0x400, 1, VDM_V86) == NULL, "released-nonzero", 0, 0, 0);
    check(VdmMapFlat(0, 0, VDM_V86) == NULL, "released-map", 0, 0, 0);
    sas_init(0x200000);
    {
        unsigned char *base = VdmMapFlat(0, 0, VDM_V86);
        phy_w32(0x30000, 0x12345678);
        check(base && base[0x30000] == 0x78, "reinitialized-map", 1, 0, 0);
        check(VdmMapFlat(0, 0, VDM_PM) == NULL, "null-selector", 0, 0, 0);
    }
    sas_term();
    (void)session_thread_unbind(&owner);
    (void)session_dispose(&owner);
    fprintf(stderr, "CCPU_BIOS_ACCESS cases=%u failures=%u\n", cases, failures);
    return failures ? 1 : 0;
}
