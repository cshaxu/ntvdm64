#include "precomp.h"

extern ULONG Cpu40GdtShadowAddress;
extern ULONG IntelBase;

static LDT_ENTRY gdt[32];

static void set_dosx_idt(ULONG base, ULONG limit)
{
    LDT_ENTRY *entry = &gdt[0x88u >> 3];

    RtlZeroMemory(entry, sizeof(*entry));
    entry->BaseLow = (USHORT)base;
    entry->HighWord.Bytes.BaseMid = (UCHAR)(base >> 16);
    entry->HighWord.Bytes.BaseHi = (UCHAR)(base >> 24);
    entry->LimitLow = (USHORT)limit;
    entry->HighWord.Bits.LimitHi = (UCHAR)(limit >> 16);
    entry->HighWord.Bits.Pres = 1u;
    entry->HighWord.Bits.Sys = 1u;
    entry->HighWord.Bits.Type = 2u;
}

int main(void)
{
    ULONG base;

    /* DOSX's original 20h-byte VdmPmStackInfo prefix is shared with the
     * host VDM_DPMIINFO carrier; its extra reflector is outside that prefix.
     * Test the actual compiled ABI, not a duplicate fixture structure. */
    if (sizeof(VDM_DPMIINFO) != 36u ||
        FIELD_OFFSET(VDM_DPMIINFO, LockCount) != 0u ||
        FIELD_OFFSET(VDM_DPMIINFO, Flags) != 2u ||
        FIELD_OFFSET(VDM_DPMIINFO, SsSelector) != 4u ||
        FIELD_OFFSET(VDM_DPMIINFO, SaveSsSelector) != 6u ||
        FIELD_OFFSET(VDM_DPMIINFO, SaveEsp) != 8u ||
        FIELD_OFFSET(VDM_DPMIINFO, SaveEip) != 12u ||
        FIELD_OFFSET(VDM_DPMIINFO, DosxIntIret) != 16u ||
        FIELD_OFFSET(VDM_DPMIINFO, DosxIntIretD) != 20u ||
        FIELD_OFFSET(VDM_DPMIINFO, DosxFaultIret) != 24u ||
        FIELD_OFFSET(VDM_DPMIINFO, DosxFaultIretD) != 28u ||
        FIELD_OFFSET(VDM_DPMIINFO, DosxRmReflector) != 32u) return 12;

    /* A fresh worker has no published GDT and cannot inherit an IDTR. */
    IntelBase = (ULONG)gdt - 0x1000u;
    Cpu40GdtShadowAddress = 0u;
    if (DpmiCpu40GetDosxIdtDescriptor(&base)) return 5;

    set_dosx_idt(0x00123000u, 0x7ffu);
    if (DpmiCpu40GetDosxIdtDescriptor(&base)) return 6;

    /* Publish the final descriptor. It is the sole authority at 53:0A. */
    Cpu40GdtShadowAddress = 0x1000u;
    if (DpmiCpu40GetDosxIdtDescriptor(&base) != 0x7ff) return 7;
    if (base != 0x00123000u) return 8;

    /* A later descriptor publication replaces the source; no first-address
     * latch may survive it. */
    set_dosx_idt(0x00456000u, 0x7ffu);
    if (DpmiCpu40GetDosxIdtDescriptor(&base) != 0x7ff) return 9;
    if (base != 0x00456000u) return 10;

    set_dosx_idt(0x00456000u, 0x7feu);
    if (DpmiCpu40GetDosxIdtDescriptor(&base)) return 11;

    /* A large limit cannot make an absent descriptor usable. */
    set_dosx_idt(0xfedcba98u, 0xfffffu);
    gdt[0x88u >> 3].HighWord.Bits.Granularity = 1u;
    gdt[0x88u >> 3].HighWord.Bits.Pres = 0u;
    base = 0xfeedfaceu;
    if (DpmiCpu40GetDosxIdtDescriptor(&base) || base != 0xfeedfaceu) return 23;
    gdt[0x88u >> 3].HighWord.Bits.Pres = 1u;
    if (DpmiCpu40GetDosxIdtDescriptor(&base) != 0x7ffu || base != 0xfedcba98u) return 24;
    set_dosx_idt(0u, 0x7ffu);
    if (DpmiCpu40GetDosxIdtDescriptor(&base) != 0x7ffu || base != 0u) return 25;

    /* Compare the selected accessor against full architectural limit decoding. */
    {
        ULONG raw;
        unsigned granularity;
        for (granularity = 0; granularity != 2; ++granularity) {
            for (raw = 0; raw != 0x100000u; ++raw) {
                ULONG decoded = granularity ? (raw << 12) | 0xfffu : raw;
                set_dosx_idt(0x00456000u, raw);
                gdt[0x88u >> 3].HighWord.Bits.Granularity = granularity;
                if (DpmiCpu40GetDosxIdtDescriptor(&base) !=
                        (decoded >= 0x7ffu ? 0x7ffu : 0u)) return 22;
            }
        }
    }

    return 0;
}
