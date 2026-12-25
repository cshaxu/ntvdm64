/* Boundary unit test: compile the unchanged production function body with
 * observed CPU/descriptor dependencies. This is not a CCPU execution test. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define CCPU 1
#define DECLARE_LocalVdmContext
#define DBGTRACE(...) ((void)0)
#define EFLAGS_RF_MASK 0x10000u
#define getMODE() (mvdm_host_dpmi32_test_msw & MSW_PE)
#define MSW_PE 1u
#define EFLAGS_NT_MASK 0x4000u
#include "dpmi.h"
enum { Cpu40TableBytes = LDT_SIZE * sizeof(LDT_ENTRY) };
static BYTE mvdm_host_dpmi32_test_frame[16];
static ULONG mvdm_host_dpmi32_test_flags, mvdm_host_dpmi32_test_msw, mvdm_host_dpmi32_test_cs, mvdm_host_dpmi32_test_ss, mvdm_host_dpmi32_test_ds, mvdm_host_dpmi32_test_es, mvdm_host_dpmi32_test_fs, mvdm_host_dpmi32_test_gs, mvdm_host_dpmi32_test_eip, mvdm_host_dpmi32_test_esp, mvdm_host_dpmi32_test_cpl;
static ULONG Cpu40GdtShadowAddress, mvdm_host_dpmi32_test_gdt, mvdm_host_dpmi32_test_idt;
static LDT_ENTRY mvdm_host_dpmi32_test_table[32];
static ULONG IntelBase;
static unsigned mvdm_host_dpmi32_test_writes, mvdm_host_dpmi32_test_reentries, mvdm_host_dpmi32_test_bad_order;
#define getSS() ((USHORT)mvdm_host_dpmi32_test_ss)
#define getSP() ((USHORT)mvdm_host_dpmi32_test_esp)
#define getMSW() mvdm_host_dpmi32_test_msw
#define getEFLAGS() mvdm_host_dpmi32_test_flags
#define getCS() mvdm_host_dpmi32_test_cs
#define getIP() ((USHORT)mvdm_host_dpmi32_test_eip)
#define getCR0() mvdm_host_dpmi32_test_msw
#define setEFLAGS(v) (mvdm_host_dpmi32_test_writes++, mvdm_host_dpmi32_test_flags=(v))
static void setMSW(ULONG value) {
    ++mvdm_host_dpmi32_test_writes; mvdm_host_dpmi32_test_msw=value;
}
#define setCPL(v) (mvdm_host_dpmi32_test_writes++, mvdm_host_dpmi32_test_cpl=(v))
#define setCS(v) (mvdm_host_dpmi32_test_writes++, mvdm_host_dpmi32_test_cs=(v))
#define setSS(v) (mvdm_host_dpmi32_test_writes++, mvdm_host_dpmi32_test_ss=(v))
#define setDS(v) (mvdm_host_dpmi32_test_writes++, mvdm_host_dpmi32_test_ds=(v))
#define setES(v) (mvdm_host_dpmi32_test_writes++, mvdm_host_dpmi32_test_es=(v))
#define setFS(v) (mvdm_host_dpmi32_test_writes++, mvdm_host_dpmi32_test_fs=(v))
#define setGS(v) (mvdm_host_dpmi32_test_writes++, mvdm_host_dpmi32_test_gs=(v))
#define setEIP(v) (mvdm_host_dpmi32_test_writes++, mvdm_host_dpmi32_test_eip=(v))
#define setESP(v) (mvdm_host_dpmi32_test_writes++, mvdm_host_dpmi32_test_esp=(v))
static PCHAR VdmMapFlat(USHORT segment, ULONG offset, ULONG pm) {
    if (segment != 0x1000 || offset != 0x20 || pm != 0) ++mvdm_host_dpmi32_test_bad_order;
    return (PCHAR)mvdm_host_dpmi32_test_frame;
}
static void c_setGDT_BASE_LIMIT(ULONG base, USHORT limit) {
    if (mvdm_host_dpmi32_test_msw & MSW_PE || limit != 0xfff7) ++mvdm_host_dpmi32_test_bad_order;
    mvdm_host_dpmi32_test_gdt=base;
}
#include "pm_idt.inc"
static void c_setIDT_BASE_LIMIT(ULONG base, USHORT limit) {
    if (mvdm_host_dpmi32_test_msw & MSW_PE || limit != 0x7ff) ++mvdm_host_dpmi32_test_bad_order;
    mvdm_host_dpmi32_test_idt=base;
}
static BOOL mvdm_softpc_wow_page_domain_reenter_protected(void) {
    if (!(mvdm_host_dpmi32_test_msw & MSW_PE) || mvdm_host_dpmi32_test_cs != 0x1000 || mvdm_host_dpmi32_test_ss != 0x1000 || mvdm_host_dpmi32_test_reentries)
        ++mvdm_host_dpmi32_test_bad_order;
    ++mvdm_host_dpmi32_test_reentries; return TRUE;
}
#define c_getCR3() 0u
#define c_getDS_BASE() 0u
#define c_getDS_LIMIT() 0xffffu
#define compat_worker_report_dpmi_mode_state(...) ((void)0)
#include "pm_entry_body.inc"

int main(void) {
    ULONG input;
    LDT_ENTRY *gate = &mvdm_host_dpmi32_test_table[0x88 >> 3];
    unsigned test, failed=0;
    USHORT ds0=0x167, ss0=0x17f, cs0=0xcf;
    ULONG ip0=0x1101, sp0=0xff0;
    IntelBase=(ULONG)(ULONG_PTR)mvdm_host_dpmi32_test_table - 0x11000;
    gate->HighWord.Bits.Pres=1;
    gate->BaseLow=0x2000;
    gate->HighWord.Bytes.BaseMid=2;
    memcpy(mvdm_host_dpmi32_test_frame,&ds0,2); memcpy(mvdm_host_dpmi32_test_frame+2,&sp0,4);
    memcpy(mvdm_host_dpmi32_test_frame+6,&ss0,2); memcpy(mvdm_host_dpmi32_test_frame+8,&ip0,4);
    memcpy(mvdm_host_dpmi32_test_frame+12,&cs0,2);
    /* Exhaust every low FLAGS combination, including NT absent/present,
     * both IF states, every IOPL and arithmetic/direction flags. */
    for(test=0;test<131072+3;test++) {
        input=test<131072 ? test : 0x7297u;
        mvdm_host_dpmi32_test_flags=input; mvdm_host_dpmi32_test_msw=0x10; mvdm_host_dpmi32_test_ss=0x1000; mvdm_host_dpmi32_test_esp=0x20;
        mvdm_host_dpmi32_test_cs=mvdm_host_dpmi32_test_ds=mvdm_host_dpmi32_test_es=mvdm_host_dpmi32_test_fs=mvdm_host_dpmi32_test_gs=0x1000; mvdm_host_dpmi32_test_cpl=0; mvdm_host_dpmi32_test_eip=0;
        mvdm_host_dpmi32_test_writes=mvdm_host_dpmi32_test_reentries=mvdm_host_dpmi32_test_bad_order=0; mvdm_host_dpmi32_test_gdt=0x44000; mvdm_host_dpmi32_test_idt=0x55000;
        gate->HighWord.Bits.Pres=test!=131072;
        gate->LimitLow=test==131074 ? 0x7fe : (test & 1) ? 0xffff : 0x7ff;
        gate->HighWord.Bytes.BaseHi=(BYTE)(input >> 8);
        Cpu40GdtShadowAddress=test==131073 ? 0 : 0x11000;
        switch_to_protected_mode();
        if (test>=131072) {
            failed += mvdm_host_dpmi32_test_flags!=input || mvdm_host_dpmi32_test_msw!=0x10 || mvdm_host_dpmi32_test_writes || mvdm_host_dpmi32_test_reentries ||
                mvdm_host_dpmi32_test_gdt!=0x44000 || mvdm_host_dpmi32_test_idt!=0x55000;
        } else {
            failed += mvdm_host_dpmi32_test_flags!=(input & ~(EFLAGS_NT_MASK | EFLAGS_RF_MASK)) || mvdm_host_dpmi32_test_msw!=0x11 ||
                mvdm_host_dpmi32_test_cs!=cs0 || mvdm_host_dpmi32_test_ss!=ss0 || mvdm_host_dpmi32_test_ds!=ds0 || mvdm_host_dpmi32_test_es || mvdm_host_dpmi32_test_fs || mvdm_host_dpmi32_test_gs ||
                mvdm_host_dpmi32_test_eip!=ip0 || mvdm_host_dpmi32_test_esp!=sp0 || mvdm_host_dpmi32_test_cpl!=3 || mvdm_host_dpmi32_test_reentries!=1 ||
                mvdm_host_dpmi32_test_idt!=(0x22000u | ((input & 0xff00u) << 16)) || mvdm_host_dpmi32_test_gdt!=Cpu40GdtShadowAddress;
        }
        failed += mvdm_host_dpmi32_test_bad_order!=0;
    }
    printf("PM_ENTRY_CONTRACT cases=%u failed=%u (production IDT reader, mock CPU)\n",test,failed);
    return failed!=0;
}
