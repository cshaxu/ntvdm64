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
static int translated, vm, cpl, selectors_set = 1;
static IU16 code_sel = 0x14, data_sel = 0x0c;
static unsigned calls, access, operation, segment, errors;
static IU32 written;
static int c_getPG(void) { return 1; }
static int getCPL(void) { return cpl; }
static int getVM(void) { return vm; }
static int getPE(void) { return 1; }
static int xtrn2phy(LIN_ADDR a, IUM8 request, PHY_ADDR *p)
{
    access = request;
    *p = a;
    return translated;
}
static IU8 phy_r8(PHY_ADDR a) { return 0x78; }
static IU16 phy_r16(PHY_ADDR a) { return 0x5678; }
static IU32 phy_r32(PHY_ADDR a) { return 0x12345678; }
static void phy_w8(PHY_ADDR a, IU8 v) { written = v; }
static void phy_w16(PHY_ADDR a, IU16 v) { written = v; }
static void phy_w32(PHY_ADDR a, IU32 v) { written = v; }
static IU32 biosDoInst(IU16 cs, IU32 off, IU32 eax, IU16 ds, IU32 address)
{
    ++calls;
    segment = cs;
    operation = off;
    written = eax;
    if (ds != data_sel || address != 0x4000) ++errors;
    return 0x12345678;
}
#include "original_bios_width.h"

int main(void)
{
    static const IU32 values[] = { 0x78, 0x5678, 0x12345678 };
    unsigned mode, op;
    for (mode = 0; mode < 5; ++mode) {
        vm = mode == 4;
        cpl = vm ? 3 : mode;
        for (translated = 0; translated <= 1; ++translated) {
            for (op = 0; op < 6; ++op) {
                unsigned expected = (vm ? 6 : cpl == 3 ? 2 : 0) + (op >= 3);
                IU32 value = values[op % 3];
                calls = written = 0;
                access = 0xff;
                switch (op) {
                case 0: written = bios_read_byte(0x4000); break;
                case 1: written = bios_read_word(0x4000); break;
                case 2: written = bios_read_double(0x4000); break;
                case 3: bios_write_byte(0x4000, (IU8)value); break;
                case 4: bios_write_word(0x4000, (IU16)value); break;
                case 5: bios_write_double(0x4000, value); break;
                }
                if (access != expected || written != value || calls != !translated ||
                    (calls && (operation != op || segment != (vm ? BIOS_VIRTUALISE_SEGMENT : code_sel)))) {
                    printf("mode=%u mapped=%d op=%u access=%u value=%08x\n",
                           mode, translated, op, access, written);
                    ++errors;
                }
            }
        }
    }
    printf("SAS BIOS 60 cases, %u errors\n", errors);
    return errors != 0;
}
