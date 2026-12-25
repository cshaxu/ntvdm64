#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#pragma pack(push,1)
typedef struct { USHORT CsSelector, Flags; ULONG Eip; } mvdm_host_dpmi32_test_handler;
#pragma pack(pop)
mvdm_host_dpmi32_test_handler DpmiInterruptHandlers[256];
typedef struct { USHORT CsSelector, SsSelector; ULONG Eip, Esp, Flags; } mvdm_host_dpmi32_test_fault_handler;
mvdm_host_dpmi32_test_fault_handler DpmiFaultHandlers[32];
extern BOOL __cdecl DpmiSwIntHandler(ULONG);
extern BOOL __cdecl DpmiHwIntHandler(ULONG);
void *Idt;
ULONG Cpu40GdtShadowAddress;
enum { MVDM_HOST_DPMI32_TEST_TEST_DOSX_LDT=0x1000+0x1fff*sizeof(LDT_ENTRY) };
static ULONG mvdm_host_dpmi32_test_active_gdt, mvdm_host_dpmi32_test_active_ldt;
ULONG c_getGDT_BASE(void) { return mvdm_host_dpmi32_test_active_gdt; }
ULONG c_getLDT_BASE(void) { return mvdm_host_dpmi32_test_active_ldt; }
/* This fixture has no WOW page domain; the real domain is exercised separately. */
int mvdm_softpc_wow_page_domain_owns_gdt(unsigned long base) { (void)base; return 0; }
extern BOOL __cdecl DpmiFaultHandler(ULONG, ULONG);
extern void __cdecl DpmiFaultHandlerIret32(void);
extern void __cdecl DpmiIntHandlerIret32(void);
extern int mvdm_host_dpmi32_test_verify_monitor_tib_layout(void);
static LDT_ENTRY mvdm_host_dpmi32_test_descriptors[4]; LDT_ENTRY *Ldt=mvdm_host_dpmi32_test_descriptors;
static BYTE mvdm_host_dpmi32_test_memory[131072]; ULONG IntelBase=(ULONG)(ULONG_PTR)mvdm_host_dpmi32_test_memory;
/* This selected-object fixture has no CCPU page tables; retain its existing
 * SIM32 seam. Real mapped instruction fetch is covered by the CCPU fixture. */
unsigned long c_getCR0(void) { return 0; }
unsigned long c_sas_memory_size(void) { return sizeof(mvdm_host_dpmi32_test_memory); }
int c_sas_memory_type(unsigned long p) { (void)p; return 0; }
int xtrn2phy(unsigned long l, unsigned char a, unsigned long *p)
{ (void)a; *p=l; return 1; }
unsigned char *c_GetPhyAdd(unsigned long p) { return mvdm_host_dpmi32_test_memory+p; }
static USHORT mvdm_host_dpmi32_test_ss=16,mvdm_host_dpmi32_test_cs=0x20;
static ULONG mvdm_host_dpmi32_test_sp=0x100,mvdm_host_dpmi32_test_ip=0x30;
static ULONG mvdm_host_dpmi32_test_flags=0x4321,mvdm_host_dpmi32_test_msw,mvdm_host_dpmi32_test_mock_cr0,mvdm_host_dpmi32_test_mappings,mvdm_host_dpmi32_test_targets,mvdm_host_dpmi32_test_dispatches,mvdm_host_dpmi32_test_iret_reports;
static ULONG mvdm_host_dpmi32_test_mock_eax,mvdm_host_dpmi32_test_mock_ebp,mvdm_host_dpmi32_test_ldt_publications,mvdm_host_dpmi32_test_mock_cf;
static BOOL mvdm_host_dpmi32_test_mapping_unavailable,mvdm_host_dpmi32_test_selector_resolves,mvdm_host_dpmi32_test_flat_mapping_unavailable;
USHORT CurrentAppFlags, DosxRmCodeSelector, LockedPMStackSel;
ULONG LockedPMStackCount;
ULONG PMLockOrigEIP,PMLockOrigSS,PMLockOrigESP,DosxFaultHandlerIret,DosxFaultHandlerIretd;
ULONG DosxIntHandlerIret,DosxIntHandlerIretd,DosxIret,DosxIretd;
/* Explicitly unreachable non-test object dependencies terminate rather than
 * pretending to implement unrelated DPMI services. */
#define MVDM_HOST_DPMI32_TEST_UNREACHED_TYPED(result, name, parameters) \
    result name parameters { fprintf(stderr,"unexpected %s\n",#name); abort(); }
#define MVDM_HOST_DPMI32_TEST_UNREACHED(name) MVDM_HOST_DPMI32_TEST_UNREACHED_TYPED(void, name, (void))
/* The original TIB provider also owns printer callbacks. This fixture never
 * opens a printer or calls the kernel VDM service. Keep that boundary fatal. */
MVDM_HOST_DPMI32_TEST_UNREACHED(getESI) MVDM_HOST_DPMI32_TEST_UNREACHED(getEDI) MVDM_HOST_DPMI32_TEST_UNREACHED(setECX) MVDM_HOST_DPMI32_TEST_UNREACHED(setEDX)
MVDM_HOST_DPMI32_TEST_UNREACHED(setEBP) MVDM_HOST_DPMI32_TEST_UNREACHED(setESI) MVDM_HOST_DPMI32_TEST_UNREACHED(setEDI)
MVDM_HOST_DPMI32_TEST_UNREACHED(DpmiAllocateVirtualMemory) MVDM_HOST_DPMI32_TEST_UNREACHED(RcErrorDialogBox) MVDM_HOST_DPMI32_TEST_UNREACHED(TerminateVDM)
MVDM_HOST_DPMI32_TEST_UNREACHED(getDX) MVDM_HOST_DPMI32_TEST_UNREACHED(getBP) MVDM_HOST_DPMI32_TEST_UNREACHED(getSI) MVDM_HOST_DPMI32_TEST_UNREACHED(getDI)
MVDM_HOST_DPMI32_TEST_UNREACHED(setAX) MVDM_HOST_DPMI32_TEST_UNREACHED(setCX) MVDM_HOST_DPMI32_TEST_UNREACHED(setDX) MVDM_HOST_DPMI32_TEST_UNREACHED(getES) MVDM_HOST_DPMI32_TEST_UNREACHED(getDS)
MVDM_HOST_DPMI32_TEST_UNREACHED(setSTATUS) MVDM_HOST_DPMI32_TEST_UNREACHED(setCR0)
MVDM_HOST_DPMI32_TEST_UNREACHED(VdmInstallHardwareIntHandler) MVDM_HOST_DPMI32_TEST_UNREACHED(VdmInstallSoftwareIntHandler)
MVDM_HOST_DPMI32_TEST_UNREACHED(VdmInstallFaultHandler)
MVDM_HOST_DPMI32_TEST_UNREACHED(mvdm_softpc_report_dpmi_iret16_state)
USHORT PMReflectorSeg, LdtMaxSel=sizeof(mvdm_host_dpmi32_test_descriptors);
ULONG DosxHungAppExit, RmBopFe, DosxRMReflector;
void *Idt;
MVDM_HOST_DPMI32_TEST_UNREACHED(setEBX) MVDM_HOST_DPMI32_TEST_UNREACHED(PMInt2fHandler)
void WINAPI DbgBreakPoint(void){abort();}
USHORT getSTATUS(void){return (USHORT)mvdm_host_dpmi32_test_flags;}
BOOL DbgBPInt(void){return FALSE;}
BOOL DbgTraceInt(void){return FALSE;}
BOOL DbgFault(ULONG number){(void)number;return FALSE;}
void *WINAPI VdmMapFlat(USHORT selector,ULONG offset,ULONG mode)
{
    (void)selector;(void)mode;
    if(mvdm_host_dpmi32_test_flat_mapping_unavailable) return NULL;
    if(offset >= sizeof(mvdm_host_dpmi32_test_memory)) abort();
    ++mvdm_host_dpmi32_test_mappings;
    return mvdm_host_dpmi32_test_memory + offset;
}

/* This fixture dispatches vector 14. The production CCPU fixture covers
 * instruction emulation for vectors 6 and 13. */
MVDM_HOST_DPMI32_TEST_UNREACHED_TYPED(UCHAR, getAL, (void))
MVDM_HOST_DPMI32_TEST_UNREACHED_TYPED(void, setAL, (UCHAR value))
MVDM_HOST_DPMI32_TEST_UNREACHED_TYPED(ULONG, c_getCS_BASE, (void))
extern BOOL CheckEIP(ULONG);
static ULONG mvdm_host_dpmi32_test_code_limit;
static USHORT mvdm_host_dpmi32_test_code_ar;
ULONG c_getCS_LIMIT(void){if(!mvdm_host_dpmi32_test_code_limit) abort(); return mvdm_host_dpmi32_test_code_limit;}
USHORT c_getCS_AR(void){if(!mvdm_host_dpmi32_test_code_limit) abort(); return mvdm_host_dpmi32_test_code_ar;}
MVDM_HOST_DPMI32_TEST_UNREACHED_TYPED(unsigned int, c_getCPL, (void))
MVDM_HOST_DPMI32_TEST_UNREACHED_TYPED(int, c_getVM, (void))
MVDM_HOST_DPMI32_TEST_UNREACHED_TYPED(void, IN8, (PULONG value, ULONG port))
MVDM_HOST_DPMI32_TEST_UNREACHED_TYPED(void, IN16, (PULONG value, ULONG port))
MVDM_HOST_DPMI32_TEST_UNREACHED_TYPED(void, IN32, (PULONG value, ULONG port))
MVDM_HOST_DPMI32_TEST_UNREACHED_TYPED(void, OUT8, (ULONG port, ULONG value))
MVDM_HOST_DPMI32_TEST_UNREACHED_TYPED(void, OUT16, (ULONG port, ULONG value))
MVDM_HOST_DPMI32_TEST_UNREACHED_TYPED(void, OUT32, (ULONG port, ULONG value))
MVDM_HOST_DPMI32_TEST_UNREACHED(ccpu386CompleteInstruction)
static ULONG mvdm_host_dpmi32_test_fault_dispatch_reports, mvdm_host_dpmi32_test_fault_stack_reports;
void mvdm_softpc_report_dpmi_fault_dispatch(ULONG number, ULONG error,
    USHORT handler_cs, ULONG handler_ip, USHORT active_cs, ULONG active_ip,
    USHORT active_ss, ULONG active_sp, ULONG frame32, USHORT source_cs, ULONG source_ip)
{
    (void)number;(void)error;(void)handler_cs;(void)handler_ip;(void)active_cs;
    (void)active_ip;(void)active_ss;(void)active_sp;(void)frame32;(void)source_cs;(void)source_ip;
    ++mvdm_host_dpmi32_test_fault_dispatch_reports;
}
void mvdm_softpc_report_dpmi_fault_stack(const char *stage, USHORT saved_ss,
    ULONG saved_sp, USHORT active_ss, ULONG active_sp, const USHORT *words, ULONG count)
{
    (void)stage;(void)saved_ss;(void)saved_sp;(void)active_ss;(void)active_sp;(void)words;(void)count;
    ++mvdm_host_dpmi32_test_fault_stack_reports;
}
USHORT getAX(void){return 1;} USHORT getBX(void){return 2;}
USHORT getCX(void){return 3;} USHORT getCS(void){return mvdm_host_dpmi32_test_cs;}
USHORT getSS(void){return mvdm_host_dpmi32_test_ss;} USHORT getSP(void){return (USHORT)mvdm_host_dpmi32_test_sp;}
USHORT getIP(void){return (USHORT)mvdm_host_dpmi32_test_ip;} ULONG getEIP(void){return mvdm_host_dpmi32_test_ip;}
ULONG getEAX(void){return mvdm_host_dpmi32_test_mock_eax;} ULONG getEBP(void){return mvdm_host_dpmi32_test_mock_ebp;}
ULONG getEBX(void){return 0;} ULONG getECX(void){return 0;}
ULONG getEDX(void){return 0;} ULONG getESP(void){return mvdm_host_dpmi32_test_sp;}
ULONG getEFLAGS(void){return mvdm_host_dpmi32_test_flags;} ULONG getMSW(void){return mvdm_host_dpmi32_test_msw;}
ULONG getCR0(void){return mvdm_host_dpmi32_test_mock_cr0;}
void setEFLAGS(ULONG x){mvdm_host_dpmi32_test_flags=x;} void setEAX(ULONG x){mvdm_host_dpmi32_test_mock_eax=x;}
void setIF(ULONG x){mvdm_host_dpmi32_test_flags=(mvdm_host_dpmi32_test_flags & ~0x200u) | (x ? 0x200u : 0u);}
void setCF(ULONG x){mvdm_host_dpmi32_test_mock_cf=x;} void setCS(USHORT x){mvdm_host_dpmi32_test_cs=x;mvdm_host_dpmi32_test_dispatches++;}
void setIP(USHORT x){mvdm_host_dpmi32_test_ip=x;} void setEIP(ULONG x){mvdm_host_dpmi32_test_ip=x;}
void setSP(USHORT x){mvdm_host_dpmi32_test_sp=(mvdm_host_dpmi32_test_sp & 0xffff0000u)|x;} void setESP(ULONG x){mvdm_host_dpmi32_test_sp=x;}
void set_current_SP(ULONG x)
{
  if (mvdm_host_dpmi32_test_descriptors[mvdm_host_dpmi32_test_ss >> 3].HighWord.Bits.Default_Big) setESP(x);
  else setSP((USHORT)x);
}
void setSS(USHORT x){mvdm_host_dpmi32_test_ss=x;}
void *Sim32pGetVDMPointer(ULONG address,ULONG mode){(void)address;(void)mode;mvdm_host_dpmi32_test_mappings++;return mvdm_host_dpmi32_test_mapping_unavailable ? NULL : mvdm_host_dpmi32_test_memory;}
BOOL selector_outside_GDT_LDT(USHORT selector,ULONG *address)
{*address=0x1000;return (selector & ~3u)==0 || !mvdm_host_dpmi32_test_selector_resolves;}
void mvdm_softpc_report_dpmi_swint(ULONG a,USHORT b,USHORT c,USHORT d,USHORT e,ULONG f)
{(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;}
void mvdm_softpc_report_dpmi_swint_target(ULONG a,USHORT b,ULONG c,USHORT d)
{(void)a;(void)b;(void)c;(void)d;mvdm_host_dpmi32_test_targets++;}
void mvdm_softpc_report_dpmi_iret16(USHORT bits,USHORT a,USHORT b,USHORT c,USHORT d,ULONG e,ULONG f)
{(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;if(bits==32)++mvdm_host_dpmi32_test_iret_reports;}
#define MVDM_HOST_DPMI32_TEST_CHECK(x) do { if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;} }while(0)
int main(int argc, char **argv){
  unsigned mode, depth, order;
  if(argc==2 && !strcmp(argv[1],"--monitor-tib-layout"))
    return mvdm_host_dpmi32_test_verify_monitor_tib_layout();
  Cpu40GdtShadowAddress=mvdm_host_dpmi32_test_active_gdt=0x1000;
  mvdm_host_dpmi32_test_active_ldt=MVDM_HOST_DPMI32_TEST_TEST_DOSX_LDT;
  Idt=mvdm_host_dpmi32_test_descriptors;
  if(argc==2 && !strcmp(argv[1],"--hardware-owner")) {
    mvdm_host_dpmi32_test_msw=1; mvdm_host_dpmi32_test_flags=0x302; mvdm_host_dpmi32_test_sp=0x100; mvdm_host_dpmi32_test_ip=0x30;
    Cpu40GdtShadowAddress=mvdm_host_dpmi32_test_active_gdt=0x1000;
    mvdm_host_dpmi32_test_active_ldt=MVDM_HOST_DPMI32_TEST_TEST_DOSX_LDT;
    for(mode=0;mode<5;mode++) {
      Ldt=mode==0 ? NULL : mvdm_host_dpmi32_test_descriptors;
      Idt=mode==1 ? NULL : mvdm_host_dpmi32_test_descriptors;
      mvdm_host_dpmi32_test_active_gdt=mode==2 ? 0x3000 : 0x1000;
      mvdm_host_dpmi32_test_active_ldt=mode==0 ? 0 : mode==3 ? 0x4000 : MVDM_HOST_DPMI32_TEST_TEST_DOSX_LDT;
      if(mode==4) {
        Cpu40GdtShadowAddress=mvdm_host_dpmi32_test_active_gdt=0;
        mvdm_host_dpmi32_test_active_ldt=0;
      }
      MVDM_HOST_DPMI32_TEST_CHECK(!DpmiHwIntHandler(8));
      MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_flags==0x302 && mvdm_host_dpmi32_test_sp==0x100 && mvdm_host_dpmi32_test_ip==0x30 && mvdm_host_dpmi32_test_dispatches==0 &&
            LockedPMStackCount==0 && mvdm_host_dpmi32_test_mappings==0);
    }
    puts("DPMI_HARDWARE_OWNER_OK absent_tables=2 changed_tables=2 unchanged_cpu=1 unbound=1");
    return 0;
  }
  if(argc==2 && !strcmp(argv[1],"--wow-signature-mode")) {
    mvdm_host_dpmi32_test_msw=1; mvdm_host_dpmi32_test_flags=0x23302; mvdm_host_dpmi32_test_mock_eax=mvdm_host_dpmi32_test_mock_ebp=0xf0f0f0f1u;
    MVDM_HOST_DPMI32_TEST_CHECK(!DpmiSwIntHandler(0x2a));
    MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_ldt_publications==0 && mvdm_host_dpmi32_test_mock_eax==0xf0f0f0f1u && mvdm_host_dpmi32_test_flags==0x23302);
    mvdm_host_dpmi32_test_msw=0; mvdm_host_dpmi32_test_flags=0x3302;
    *(USHORT *)(mvdm_host_dpmi32_test_memory+0x2a*4)=0x4567;
    *(USHORT *)(mvdm_host_dpmi32_test_memory+0x2a*4+2)=0x1234;
    MVDM_HOST_DPMI32_TEST_CHECK(DpmiSwIntHandler(0x2a));
    MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_cs==0x1234 && mvdm_host_dpmi32_test_ip==0x4567 && mvdm_host_dpmi32_test_sp==0xfa && mvdm_host_dpmi32_test_flags==0x3002);
    MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_ldt_publications==0 && mvdm_host_dpmi32_test_mock_eax==0xf0f0f0f1u);
    mvdm_host_dpmi32_test_msw=1;
    mvdm_host_dpmi32_test_flags=0x3302; mvdm_host_dpmi32_test_mock_cf=1;
    MVDM_HOST_DPMI32_TEST_CHECK(!DpmiSwIntHandler(0x2a));
    MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_ldt_publications==0 && mvdm_host_dpmi32_test_mock_eax==0xf0f0f0f1u && mvdm_host_dpmi32_test_mock_cf==1 && mvdm_host_dpmi32_test_flags==0x3302);
    puts("DPMI_INT2A_MODE_OWNER_OK v86=declined real=ivt protected=declined");
    return 0;
  }
  if(argc==2 && !strcmp(argv[1],"--pm-fault-failure")) {
    for (mode=0;mode<2;++mode) {
      ULONG entry_flags=0x3302u | (mode ? 0x20000u : 0u);
      mvdm_host_dpmi32_test_msw=1; mvdm_host_dpmi32_test_flags=entry_flags; mvdm_host_dpmi32_test_sp=0x200; mvdm_host_dpmi32_test_ss=0x27; mvdm_host_dpmi32_test_cs=0x37; mvdm_host_dpmi32_test_ip=0x1234;
      DpmiFaultHandlers[14].CsSelector=0;
      MVDM_HOST_DPMI32_TEST_CHECK(!DpmiFaultHandler(14,2));
      MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_flags==entry_flags && mvdm_host_dpmi32_test_sp==0x200 && mvdm_host_dpmi32_test_ss==0x27 && mvdm_host_dpmi32_test_cs==0x37 && mvdm_host_dpmi32_test_ip==0x1234);
      mvdm_host_dpmi32_test_descriptors[1].HighWord.Bits.Pres=1; DpmiFaultHandlers[14].CsSelector=0x0f;
      for(depth=0;depth<2;++depth) {
        mvdm_host_dpmi32_test_flags=entry_flags; mvdm_host_dpmi32_test_sp=depth ? 0x21 : 0x200; mvdm_host_dpmi32_test_ss=depth ? 0x17 : 0x27;
        mvdm_host_dpmi32_test_cs=0x37; mvdm_host_dpmi32_test_ip=0x1234; LockedPMStackSel=0x17; LockedPMStackCount=depth;
        mvdm_host_dpmi32_test_descriptors[2].LimitLow=depth ? 0xffff : 1;
        MVDM_HOST_DPMI32_TEST_CHECK(!DpmiFaultHandler(14,2));
        printf("DPMI_PM_FAULT_REJECT depth=%u flags=%lx ss=%x sp=%lx count=%lu\n",
               depth,mvdm_host_dpmi32_test_flags,mvdm_host_dpmi32_test_ss,mvdm_host_dpmi32_test_sp,LockedPMStackCount);
        MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_flags==entry_flags && mvdm_host_dpmi32_test_sp==(depth ? 0x21u : 0x200u) &&
              mvdm_host_dpmi32_test_ss==(depth ? 0x17 : 0x27) && mvdm_host_dpmi32_test_cs==0x37 && mvdm_host_dpmi32_test_ip==0x1234 && LockedPMStackCount==depth);
      }
    }
    puts("DPMI_PM_FAULT_FAILURE_ROLLBACK_OK absent=1 first=1 nested=1");
    return 0;
  }
  if(argc==2 && strcmp(argv[1],"--pm-fault-vector14")==0) {
    mvdm_host_dpmi32_test_msw=1; mvdm_host_dpmi32_test_flags=0x3302; mvdm_host_dpmi32_test_sp=0x200; mvdm_host_dpmi32_test_ss=0x27; mvdm_host_dpmi32_test_cs=0x37; mvdm_host_dpmi32_test_ip=0x1234;
    mvdm_host_dpmi32_test_descriptors[1].HighWord.Bits.Pres=1; mvdm_host_dpmi32_test_descriptors[2].LimitLow=0xffff;
    LockedPMStackSel=0x17; LockedPMStackCount=0; CurrentAppFlags=0;
    DpmiFaultHandlers[14].CsSelector=0x0f; DpmiFaultHandlers[14].Eip=0x555;
    mvdm_host_dpmi32_test_active_gdt+=8;
    MVDM_HOST_DPMI32_TEST_CHECK(!DpmiFaultHandler(14, 2));
    MVDM_HOST_DPMI32_TEST_CHECK(!mvdm_host_dpmi32_test_mappings && !LockedPMStackCount && mvdm_host_dpmi32_test_sp==0x200 && mvdm_host_dpmi32_test_flags==0x3302);
    mvdm_host_dpmi32_test_active_gdt=Cpu40GdtShadowAddress;
    mvdm_host_dpmi32_test_flags|=0x20000;
    MVDM_HOST_DPMI32_TEST_CHECK(!DpmiFaultHandler(14, 2));
    MVDM_HOST_DPMI32_TEST_CHECK(!mvdm_host_dpmi32_test_mappings && !LockedPMStackCount && mvdm_host_dpmi32_test_sp==0x200 && mvdm_host_dpmi32_test_flags==0x23302);
    mvdm_host_dpmi32_test_flags=0x3302;
    MVDM_HOST_DPMI32_TEST_CHECK(DpmiFaultHandler(14, 2));
    MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_flags==0x3002 && mvdm_host_dpmi32_test_ss==0x17 && mvdm_host_dpmi32_test_sp==0xfd0 && mvdm_host_dpmi32_test_cs==0x0f && mvdm_host_dpmi32_test_ip==0x555);
    MVDM_HOST_DPMI32_TEST_CHECK(*(USHORT *)(mvdm_host_dpmi32_test_memory+0xfd4)==2 && *(USHORT *)(mvdm_host_dpmi32_test_memory+0xfd6)==0x1234 &&
          *(USHORT *)(mvdm_host_dpmi32_test_memory+0xfd8)==0x37 && *(USHORT *)(mvdm_host_dpmi32_test_memory+0xfda)==0x3302 &&
          *(USHORT *)(mvdm_host_dpmi32_test_memory+0xfdc)==0x200 && *(USHORT *)(mvdm_host_dpmi32_test_memory+0xfde)==0x27);
    /* Register and complete stack-image assertions above witness dispatch. */
    puts("DPMI_PM_VECTOR14_FRAME_OK");
    return 0;
  }
  if (argc != 1) return 2;
  mvdm_host_dpmi32_test_msw=1; mvdm_host_dpmi32_test_descriptors[2].LimitLow=0xffff; MVDM_HOST_DPMI32_TEST_CHECK(!DpmiSwIntHandler(0x31)); MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_mappings==0 && mvdm_host_dpmi32_test_flags==0x4321);
  mvdm_host_dpmi32_test_descriptors[1].HighWord.Bits.Pres=1; DpmiInterruptHandlers[0x31].CsSelector=15;
  mvdm_host_dpmi32_test_active_ldt+=8;
  MVDM_HOST_DPMI32_TEST_CHECK(!DpmiSwIntHandler(0x31));
  MVDM_HOST_DPMI32_TEST_CHECK(!mvdm_host_dpmi32_test_mappings && !mvdm_host_dpmi32_test_dispatches && mvdm_host_dpmi32_test_sp==0x100 && mvdm_host_dpmi32_test_flags==0x4321);
  mvdm_host_dpmi32_test_active_ldt=MVDM_HOST_DPMI32_TEST_TEST_DOSX_LDT;
  mvdm_host_dpmi32_test_flags|=0x20000;
  MVDM_HOST_DPMI32_TEST_CHECK(!DpmiSwIntHandler(0x31));
  MVDM_HOST_DPMI32_TEST_CHECK(!mvdm_host_dpmi32_test_mappings && !mvdm_host_dpmi32_test_dispatches && mvdm_host_dpmi32_test_sp==0x100 && mvdm_host_dpmi32_test_flags==0x24321);
  mvdm_host_dpmi32_test_flags=0x4321;
  MVDM_HOST_DPMI32_TEST_CHECK(DpmiSwIntHandler(0x31)); MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_mappings==1 && mvdm_host_dpmi32_test_dispatches==1);
  MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==0xfa && *(USHORT *)(mvdm_host_dpmi32_test_memory+0xfa)==0x30);
  mvdm_host_dpmi32_test_msw=1; mvdm_host_dpmi32_test_sp=2; mvdm_host_dpmi32_test_descriptors[2].LimitLow=0xffff;
  MVDM_HOST_DPMI32_TEST_CHECK(!DpmiSwIntHandler(0x31)); MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==2 && mvdm_host_dpmi32_test_dispatches==1);
  puts("DPMI_SWINT_SELECTED_OBJECT_OK absent=1 protected=1 stack_failure=1");
  mvdm_host_dpmi32_test_msw=0;
  mvdm_host_dpmi32_test_flags=0x4321; mvdm_host_dpmi32_test_ss=16;
  /* NT4 PushInt selects frame width from the installed handler, independently
   * of the interrupted application's 16/32-bit flag. */
  mvdm_host_dpmi32_test_descriptors[1].HighWord.Bits.Type=0x1a; /* present readable code, DPL 3 */
  mvdm_host_dpmi32_test_descriptors[1].HighWord.Bits.Dpl=3;
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Type=0x12; /* writable stack data, DPL 3 */
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Dpl=3;
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Pres=1;
  for (order=0;order<8;++order) {
    mode=order ^ 2u;
    ULONG top=(mode & 4) ? 0x10100u : 0x100u;
    BOOL wide=(mode & 2) != 0;
    memset(mvdm_host_dpmi32_test_memory,0,sizeof(mvdm_host_dpmi32_test_memory));
    mvdm_host_dpmi32_test_descriptors[2].LimitLow=0xffff;
    mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.LimitHi=(mode & 4) ? 1 : 0;
    mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Default_Big=(mode & 4) != 0;
    mvdm_host_dpmi32_test_descriptors[1].LimitLow=0xffff;
    mvdm_host_dpmi32_test_descriptors[1].HighWord.Bits.LimitHi=1;
    mvdm_host_dpmi32_test_descriptors[1].HighWord.Bits.Default_Big=1;
    mvdm_host_dpmi32_test_ss=0x17;mvdm_host_dpmi32_test_cs=0x27;mvdm_host_dpmi32_test_sp=(mode & 4) ? top : (0xabcd0000u | top);
    mvdm_host_dpmi32_test_ip=0x12345678;mvdm_host_dpmi32_test_flags=0x202;mvdm_host_dpmi32_test_msw=1;
    CurrentAppFlags=(USHORT)(mode & 1);
    DpmiInterruptHandlers[0x31].Flags=(USHORT)(wide ? 2 : 0);
    DpmiInterruptHandlers[0x31].Eip=0x14321;
    MVDM_HOST_DPMI32_TEST_CHECK(DpmiSwIntHandler(0x31));
    if (wide) {
      MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==((mode & 4) ? top-12 : (0xabcd0000u | (top-12))));
      MVDM_HOST_DPMI32_TEST_CHECK(*(ULONG *)(mvdm_host_dpmi32_test_memory+top-12)==0x12345678 &&
            *(ULONG *)(mvdm_host_dpmi32_test_memory+top-8)==0x27 && *(ULONG *)(mvdm_host_dpmi32_test_memory+top-4)==0x202 &&
            mvdm_host_dpmi32_test_ip==0x14321);
    } else {
      MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==((mode & 4) ? top-6 : (0xabcd0000u | (top-6))));
      MVDM_HOST_DPMI32_TEST_CHECK(*(USHORT *)(mvdm_host_dpmi32_test_memory+top-6)==0x5678 &&
            *(USHORT *)(mvdm_host_dpmi32_test_memory+top-4)==0x27 && *(USHORT *)(mvdm_host_dpmi32_test_memory+top-2)==0x202 &&
            mvdm_host_dpmi32_test_ip==0x4321);
    }
    MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_cs==15);
  }
  memset(mvdm_host_dpmi32_test_memory,0x5a,sizeof(mvdm_host_dpmi32_test_memory));
  mvdm_host_dpmi32_test_ss=0x17;mvdm_host_dpmi32_test_cs=0x27;mvdm_host_dpmi32_test_sp=8;mvdm_host_dpmi32_test_ip=0x1234;mvdm_host_dpmi32_test_flags=0x302;mvdm_host_dpmi32_test_msw=1;
  mvdm_host_dpmi32_test_descriptors[2].LimitLow=0xffff;mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.LimitHi=0;
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Default_Big=0;
  CurrentAppFlags=0;DpmiInterruptHandlers[0x31].Flags=2;
  MVDM_HOST_DPMI32_TEST_CHECK(!DpmiSwIntHandler(0x31));
  MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==8 && mvdm_host_dpmi32_test_cs==0x27 && mvdm_host_dpmi32_test_ip==0x1234 && mvdm_host_dpmi32_test_flags==0x302 && mvdm_host_dpmi32_test_memory[0]==0x5a);
  mvdm_host_dpmi32_test_flags=0x202;
  CurrentAppFlags=1;DpmiInterruptHandlers[0x31].Flags=0;
  MVDM_HOST_DPMI32_TEST_CHECK(DpmiSwIntHandler(0x31));
  MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==2 && *(USHORT *)(mvdm_host_dpmi32_test_memory+2)==0x1234);
  puts("DPMI_SWINT_HANDLER_WIDTH_OK app=2 handler=2 stack=2");
  /* XP expands the inclusive segment limit before converting it to
   * the allowed top-of-stack offset. */
  mvdm_host_dpmi32_test_ss=0x17;mvdm_host_dpmi32_test_cs=0x27;mvdm_host_dpmi32_test_sp=0x101;mvdm_host_dpmi32_test_ip=0x1234;mvdm_host_dpmi32_test_flags=0x202;mvdm_host_dpmi32_test_msw=1;
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Default_Big=1;
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Type=0x12;
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Granularity=0;
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.LimitHi=0;mvdm_host_dpmi32_test_descriptors[2].LimitLow=0x100;
  DpmiInterruptHandlers[0x31].Flags=2;
  MVDM_HOST_DPMI32_TEST_CHECK(DpmiSwIntHandler(0x31)); MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==0xf5);
  mvdm_host_dpmi32_test_ss=0x17;mvdm_host_dpmi32_test_cs=0x27;mvdm_host_dpmi32_test_sp=0x102;mvdm_host_dpmi32_test_ip=0x1234;mvdm_host_dpmi32_test_flags=0x202;
  MVDM_HOST_DPMI32_TEST_CHECK(!DpmiSwIntHandler(0x31)); MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==0x102);
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Type=0x16; /* expand-down */
  mvdm_host_dpmi32_test_ss=0x17;mvdm_host_dpmi32_test_cs=0x27;mvdm_host_dpmi32_test_sp=0x10c;mvdm_host_dpmi32_test_ip=0x1234;mvdm_host_dpmi32_test_flags=0x202;
  MVDM_HOST_DPMI32_TEST_CHECK(!DpmiSwIntHandler(0x31)); MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==0x10c);
  mvdm_host_dpmi32_test_ss=0x17;mvdm_host_dpmi32_test_cs=0x27;mvdm_host_dpmi32_test_sp=0x10d;mvdm_host_dpmi32_test_ip=0x1234;mvdm_host_dpmi32_test_flags=0x202;
  MVDM_HOST_DPMI32_TEST_CHECK(DpmiSwIntHandler(0x31)); MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==0x101);
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Type=0x12;
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Granularity=1;mvdm_host_dpmi32_test_descriptors[2].LimitLow=0x10;
  mvdm_host_dpmi32_test_ss=0x17;mvdm_host_dpmi32_test_cs=0x27;mvdm_host_dpmi32_test_sp=0x11000;mvdm_host_dpmi32_test_ip=0x1234;mvdm_host_dpmi32_test_flags=0x202;
  MVDM_HOST_DPMI32_TEST_CHECK(DpmiSwIntHandler(0x31)); MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==0x10ff4);
  mvdm_host_dpmi32_test_ss=0x17;mvdm_host_dpmi32_test_cs=0x27;mvdm_host_dpmi32_test_sp=0x11001;mvdm_host_dpmi32_test_ip=0x1234;mvdm_host_dpmi32_test_flags=0x202;
  MVDM_HOST_DPMI32_TEST_CHECK(!DpmiSwIntHandler(0x31)); MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==0x11001);
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.LimitHi=15;mvdm_host_dpmi32_test_descriptors[2].LimitLow=0xffff;
  mvdm_host_dpmi32_test_ss=0x17;mvdm_host_dpmi32_test_cs=0x27;mvdm_host_dpmi32_test_sp=0x11000;mvdm_host_dpmi32_test_ip=0x1234;mvdm_host_dpmi32_test_flags=0x202;
  MVDM_HOST_DPMI32_TEST_CHECK(DpmiSwIntHandler(0x31)); MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==0x10ff4);
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.LimitHi=0;
  mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Granularity=0;
  puts("DPMI_SWINT_STACK_LIMIT_OK normal=2 expand=2 granular=2");
  mvdm_host_dpmi32_test_ss=0x17;mvdm_host_dpmi32_test_cs=0x27;mvdm_host_dpmi32_test_sp=0x100;mvdm_host_dpmi32_test_ip=0x1234;mvdm_host_dpmi32_test_flags=0x302;mvdm_host_dpmi32_test_msw=1;
  mvdm_host_dpmi32_test_flat_mapping_unavailable=TRUE;
  MVDM_HOST_DPMI32_TEST_CHECK(!DpmiSwIntHandler(0x31));
  MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_sp==0x100 && mvdm_host_dpmi32_test_cs==0x27 && mvdm_host_dpmi32_test_ip==0x1234 && mvdm_host_dpmi32_test_flags==0x302);
  mvdm_host_dpmi32_test_flat_mapping_unavailable=FALSE;
  puts("DPMI_SWINT_NULL_FLAT_NO_DISPATCH_OK");
  /* Real selected fault-return body, with controlled register and memory
   * boundaries. Different stack descriptor sizes select SP versus ESP. */
  for (mode=0;mode<2;++mode) for (depth=1;depth<=2;++depth) {
    ULONG offset=mode ? 0x10020u : 0x20u;
    memset(mvdm_host_dpmi32_test_memory,0,sizeof(mvdm_host_dpmi32_test_memory));
    *(ULONG *)(mvdm_host_dpmi32_test_memory+offset+4)=0x12345678u;
    *(ULONG *)(mvdm_host_dpmi32_test_memory+offset+8)=0x2345u;
    *(ULONG *)(mvdm_host_dpmi32_test_memory+offset+12)=0x202u;
    *(ULONG *)(mvdm_host_dpmi32_test_memory+offset+16)=0x87654321u;
    *(USHORT *)(mvdm_host_dpmi32_test_memory+offset+20)=0x37u;
    mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Default_Big=mode;
    mvdm_host_dpmi32_test_ss=16;mvdm_host_dpmi32_test_sp=0x10020u;mvdm_host_dpmi32_test_ip=0;mvdm_host_dpmi32_test_cs=0;mvdm_host_dpmi32_test_flags=0;
    LockedPMStackCount=(USHORT)depth;
    PMLockOrigEIP=0xabcdu;PMLockOrigSS=0x18u;PMLockOrigESP=0x200u;
    DpmiFaultHandlerIret32();
    MVDM_HOST_DPMI32_TEST_CHECK(LockedPMStackCount==depth-1 && mvdm_host_dpmi32_test_ip==0x12345678u && mvdm_host_dpmi32_test_cs==0x2345u &&
          mvdm_host_dpmi32_test_flags==0x202u && mvdm_host_dpmi32_test_sp==0x87654321u && mvdm_host_dpmi32_test_ss==0x37u);
  }
  puts("DPMI_FAULT_IRET32_SELECTED_OBJECT_OK stacks=2 nesting=2 registers=full");
  /* Nested return retains the locked stack; the last return constructs the
   * original 32-bit EIP/CS/EFLAGS frame on the restored application stack. */
  for (mode=0;mode<2;++mode) for (depth=1;depth<=2;++depth) {
    ULONG offset=mode ? 0x10020u : 0x20u;
    ULONG original=mode ? 0x10180u : 0x180u;
    memset(mvdm_host_dpmi32_test_memory,0,sizeof(mvdm_host_dpmi32_test_memory));
    *(ULONG *)(mvdm_host_dpmi32_test_memory+offset+4)=0x2345u;
    *(ULONG *)(mvdm_host_dpmi32_test_memory+offset+8)=0x202u;
    mvdm_host_dpmi32_test_descriptors[2].HighWord.Bits.Default_Big=mode;
    mvdm_host_dpmi32_test_descriptors[3].HighWord.Bits.Default_Big=mode;
    mvdm_host_dpmi32_test_descriptors[3].HighWord.Bits.LimitHi=1;
    mvdm_host_dpmi32_test_descriptors[3].LimitLow=0xffff;
    mvdm_host_dpmi32_test_ss=16;mvdm_host_dpmi32_test_sp=0x10020u;mvdm_host_dpmi32_test_ip=0;mvdm_host_dpmi32_test_cs=0;mvdm_host_dpmi32_test_flags=0;
    CurrentAppFlags=1;LockedPMStackCount=(USHORT)depth;
    PMLockOrigEIP=0xabcdef80u;PMLockOrigSS=0x18u;PMLockOrigESP=original;
    DosxIretd=0x24680042u;
    DpmiIntHandlerIret32();
    MVDM_HOST_DPMI32_TEST_CHECK(LockedPMStackCount==depth-1 && mvdm_host_dpmi32_test_cs==0x2468u && mvdm_host_dpmi32_test_ip==0x42u);
    if(depth==1){
      MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_ss==0x18u && mvdm_host_dpmi32_test_sp==original-12u);
      MVDM_HOST_DPMI32_TEST_CHECK(*(ULONG *)(mvdm_host_dpmi32_test_memory+original-12u)==0xabcdef80u &&
            *(ULONG *)(mvdm_host_dpmi32_test_memory+original-8u)==0x2345u &&
            *(ULONG *)(mvdm_host_dpmi32_test_memory+original-4u)==0x202u);
    } else MVDM_HOST_DPMI32_TEST_CHECK(mvdm_host_dpmi32_test_ss==16 && mvdm_host_dpmi32_test_sp==0x10020u);
  }
  /* Increment is the last byte offset, not the instruction length. */
  mvdm_host_dpmi32_test_ip=0x10000fffu; mvdm_host_dpmi32_test_code_limit=0x1000;
  MVDM_HOST_DPMI32_TEST_CHECK(CheckEIP(1) && !CheckEIP(2));
  mvdm_host_dpmi32_test_code_ar=0x4000;
  MVDM_HOST_DPMI32_TEST_CHECK(!CheckEIP(0));
  mvdm_host_dpmi32_test_ip=0xfffffffeu; mvdm_host_dpmi32_test_code_limit=0xffffffffu;
  MVDM_HOST_DPMI32_TEST_CHECK(CheckEIP(1) && !CheckEIP(2));
  puts("DPMI_IP_LIMIT_OK");
  /* Each return case above checks the restored registers and full frame. */
  puts("DPMI_INT_IRET32_SELECTED_OBJECT_OK stacks=2 nesting=2 frame=full");
  return 0;
}
