/* Boundary unit test: compile the unchanged production function body with
 * observed CPU/descriptor dependencies. This is not a CCPU execution test. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define CCPU 1
#define DECLARE_LocalVdmContext
#define DBGTRACE(...) ((void)0)
#define EFLAGS_RF_MASK 0x10000u
#define getMODE() (msw & MSW_PE)
#define MSW_PE 1u
#define EFLAGS_NT_MASK 0x4000u
#include "dpmi.h"
enum { Cpu40TableBytes = LDT_SIZE * sizeof(LDT_ENTRY) };
static BYTE frame[16];
static ULONG flags, msw, cs, ss, ds, es, fs, gs, eip, esp, cpl;
static ULONG Cpu40GdtShadowAddress, gdt, idt;
static LDT_ENTRY table[32];
static ULONG IntelBase;
static unsigned writes, reentries, bad_order;
#define getSS() ((USHORT)ss)
#define getSP() ((USHORT)esp)
#define getMSW() msw
#define getEFLAGS() flags
#define getCS() cs
#define getIP() ((USHORT)eip)
#define getCR0() msw
#define setEFLAGS(v) (writes++, flags=(v))
static void setMSW(ULONG value) {
    ++writes; msw=value;
}
#define setCPL(v) (writes++, cpl=(v))
#define setCS(v) (writes++, cs=(v))
#define setSS(v) (writes++, ss=(v))
#define setDS(v) (writes++, ds=(v))
#define setES(v) (writes++, es=(v))
#define setFS(v) (writes++, fs=(v))
#define setGS(v) (writes++, gs=(v))
#define setEIP(v) (writes++, eip=(v))
#define setESP(v) (writes++, esp=(v))
static PCHAR VdmMapFlat(USHORT segment, ULONG offset, ULONG pm) {
    if (segment != 0x1000 || offset != 0x20 || pm != 0) ++bad_order;
    return (PCHAR)frame;
}
static void c_setGDT_BASE_LIMIT(ULONG base, USHORT limit) {
    if (msw & MSW_PE || limit != 0xfff7) ++bad_order;
    gdt=base;
}
#include "pm_idt.inc"
static void c_setIDT_BASE_LIMIT(ULONG base, USHORT limit) {
    if (msw & MSW_PE || limit != 0x7ff) ++bad_order;
    idt=base;
}
static BOOL mvdm_softpc_wow_page_domain_reenter_protected(void) {
    if (!(msw & MSW_PE) || cs != 0x1000 || ss != 0x1000 || reentries)
        ++bad_order;
    ++reentries; return TRUE;
}
#define c_getCR3() 0u
#define c_getDS_BASE() 0u
#define c_getDS_LIMIT() 0xffffu
#define compat_worker_report_dpmi_mode_state(...) ((void)0)
#include "pm_entry_body.inc"

int main(void) {
    ULONG input;
    LDT_ENTRY *gate = &table[0x88 >> 3];
    unsigned test, failed=0;
    USHORT ds0=0x167, ss0=0x17f, cs0=0xcf;
    ULONG ip0=0x1101, sp0=0xff0;
    IntelBase=(ULONG)(ULONG_PTR)table - 0x11000;
    gate->HighWord.Bits.Pres=1;
    gate->BaseLow=0x2000;
    gate->HighWord.Bytes.BaseMid=2;
    memcpy(frame,&ds0,2); memcpy(frame+2,&sp0,4);
    memcpy(frame+6,&ss0,2); memcpy(frame+8,&ip0,4);
    memcpy(frame+12,&cs0,2);
    /* Exhaust every low FLAGS combination, including NT absent/present,
     * both IF states, every IOPL and arithmetic/direction flags. */
    for(test=0;test<131072+3;test++) {
        input=test<131072 ? test : 0x7297u;
        flags=input; msw=0x10; ss=0x1000; esp=0x20;
        cs=ds=es=fs=gs=0x1000; cpl=0; eip=0;
        writes=reentries=bad_order=0; gdt=0x44000; idt=0x55000;
        gate->HighWord.Bits.Pres=test!=131072;
        gate->LimitLow=test==131074 ? 0x7fe : (test & 1) ? 0xffff : 0x7ff;
        gate->HighWord.Bytes.BaseHi=(BYTE)(input >> 8);
        Cpu40GdtShadowAddress=test==131073 ? 0 : 0x11000;
        switch_to_protected_mode();
        if (test>=131072) {
            failed += flags!=input || msw!=0x10 || writes || reentries ||
                gdt!=0x44000 || idt!=0x55000;
        } else {
            failed += flags!=(input & ~(EFLAGS_NT_MASK | EFLAGS_RF_MASK)) || msw!=0x11 ||
                cs!=cs0 || ss!=ss0 || ds!=ds0 || es || fs || gs ||
                eip!=ip0 || esp!=sp0 || cpl!=3 || reentries!=1 ||
                idt!=(0x22000u | ((input & 0xff00u) << 16)) || gdt!=Cpu40GdtShadowAddress;
        }
        failed += bad_order!=0;
    }
    printf("PM_ENTRY_CONTRACT cases=%u failed=%u (production IDT reader, mock CPU)\n",test,failed);
    return failed!=0;
}
