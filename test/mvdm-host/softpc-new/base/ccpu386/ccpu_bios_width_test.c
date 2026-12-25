/* Real SAS BIOS access bodies with controlled paging and instruction boundaries. */
#include <stdint.h>
#include <stdio.h>
#define LOCAL static
#define GLOBAL
#define IFN1(t,n) (t n)
#define IFN2(t,n,u,m) (t n,u m)
#define always_trace1(a,b) ((void)0)
#define sub_note_trace1(a,b,c) ((void)0)
#define PG_W 1
#define PG_U 2
enum { BIOS_RDB_OFFSET, BIOS_RDW_OFFSET, BIOS_RDD_OFFSET,
       BIOS_WRTB_OFFSET, BIOS_WRTW_OFFSET, BIOS_WRTD_OFFSET };
#define BIOS_VIRTUALISE_SEGMENT 0xf000
typedef uint8_t IU8; typedef uint16_t IU16; typedef uint32_t IU32;
typedef uint32_t LIN_ADDR; typedef uint32_t PHY_ADDR; typedef uint8_t IUM8;
static int mvdm_host_ccpu386_test_translated, mvdm_host_ccpu386_test_vm, mvdm_host_ccpu386_test_cpl, selectors_set = 1;
static IU16 code_sel = 0x14, data_sel = 0x0c;
static unsigned mvdm_host_ccpu386_test_calls, mvdm_host_ccpu386_test_access, mvdm_host_ccpu386_test_operation, mvdm_host_ccpu386_test_segment, mvdm_host_ccpu386_test_errors;
static IU32 mvdm_host_ccpu386_test_written;
static int c_getPG(void) { return 1; }
static int getCPL(void) { return mvdm_host_ccpu386_test_cpl; }
static int getVM(void) { return mvdm_host_ccpu386_test_vm; }
static int getPE(void) { return 1; }
static int xtrn2phy(LIN_ADDR a, IUM8 request, PHY_ADDR *p)
{
    mvdm_host_ccpu386_test_access = request;
    *p = a;
    return mvdm_host_ccpu386_test_translated;
}
static IU8 phy_r8(PHY_ADDR a) { return 0x78; }
static IU16 phy_r16(PHY_ADDR a) { return 0x5678; }
static IU32 phy_r32(PHY_ADDR a) { return 0x12345678; }
static void phy_w8(PHY_ADDR a, IU8 v) { mvdm_host_ccpu386_test_written = v; }
static void phy_w16(PHY_ADDR a, IU16 v) { mvdm_host_ccpu386_test_written = v; }
static void phy_w32(PHY_ADDR a, IU32 v) { mvdm_host_ccpu386_test_written = v; }
static IU32 biosDoInst(IU16 cs, IU32 off, IU32 eax, IU16 ds, IU32 address)
{
    ++mvdm_host_ccpu386_test_calls;
    mvdm_host_ccpu386_test_segment = cs;
    mvdm_host_ccpu386_test_operation = off;
    mvdm_host_ccpu386_test_written = eax;
    if (ds != data_sel || address != 0x4000) ++mvdm_host_ccpu386_test_errors;
    return 0x12345678;
}
#include "original_bios_width.h"

int main(void)
{
    static const IU32 values[] = { 0x78, 0x5678, 0x12345678 };
    unsigned mode, op;
    for (mode = 0; mode < 5; ++mode) {
        mvdm_host_ccpu386_test_vm = mode == 4;
        mvdm_host_ccpu386_test_cpl = mvdm_host_ccpu386_test_vm ? 3 : mode;
        for (mvdm_host_ccpu386_test_translated = 0; mvdm_host_ccpu386_test_translated <= 1; ++mvdm_host_ccpu386_test_translated) {
            for (op = 0; op < 6; ++op) {
                unsigned expected = (mvdm_host_ccpu386_test_vm ? 6 : mvdm_host_ccpu386_test_cpl == 3 ? 2 : 0) + (op >= 3);
                IU32 value = values[op % 3];
                mvdm_host_ccpu386_test_calls = mvdm_host_ccpu386_test_written = 0;
                mvdm_host_ccpu386_test_access = 0xff;
                switch (op) {
                case 0: mvdm_host_ccpu386_test_written = bios_read_byte(0x4000); break;
                case 1: mvdm_host_ccpu386_test_written = bios_read_word(0x4000); break;
                case 2: mvdm_host_ccpu386_test_written = bios_read_double(0x4000); break;
                case 3: bios_write_byte(0x4000, (IU8)value); break;
                case 4: bios_write_word(0x4000, (IU16)value); break;
                case 5: bios_write_double(0x4000, value); break;
                }
                if (mvdm_host_ccpu386_test_access != expected || mvdm_host_ccpu386_test_written != value || mvdm_host_ccpu386_test_calls != !mvdm_host_ccpu386_test_translated ||
                    (mvdm_host_ccpu386_test_calls && (mvdm_host_ccpu386_test_operation != op || mvdm_host_ccpu386_test_segment != (mvdm_host_ccpu386_test_vm ? BIOS_VIRTUALISE_SEGMENT : code_sel)))) {
                    printf("mode=%u mapped=%d op=%u access=%u value=%08x\n",
                           mode, mvdm_host_ccpu386_test_translated, op, mvdm_host_ccpu386_test_access, mvdm_host_ccpu386_test_written);
                    ++mvdm_host_ccpu386_test_errors;
                }
            }
        }
    }
    printf("SAS BIOS 60 cases, %u errors\n", mvdm_host_ccpu386_test_errors);
    return mvdm_host_ccpu386_test_errors != 0;
}
