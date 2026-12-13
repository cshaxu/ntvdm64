#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#pragma pack(push,1)
typedef struct { USHORT CsSelector, Flags; ULONG Eip; } HANDLER;
#pragma pack(pop)
HANDLER DpmiInterruptHandlers[256];
typedef struct { USHORT CsSelector, SsSelector; ULONG Eip, Esp, Flags; } FAULT_HANDLER;
FAULT_HANDLER DpmiFaultHandlers[32];
extern BOOL __cdecl DpmiSwIntHandler(ULONG);
extern BOOL __cdecl DpmiHwIntHandler(ULONG);
void *Idt;
ULONG Cpu40GdtShadowAddress;
enum { TestDosxLdt=0x1000+0x1fff*sizeof(LDT_ENTRY) };
static ULONG active_gdt, active_ldt;
ULONG c_getGDT_BASE(void) { return active_gdt; }
ULONG c_getLDT_BASE(void) { return active_ldt; }
/* This fixture has no WOW page domain; the real domain is exercised separately. */
int mvdm_softpc_wow_page_domain_owns_gdt(unsigned long base) { (void)base; return 0; }
extern BOOL __cdecl DpmiFaultHandler(ULONG, ULONG);
extern void __cdecl DpmiFaultHandlerIret32(void);
extern void __cdecl DpmiIntHandlerIret32(void);
extern int verify_monitor_tib_layout(void);
static LDT_ENTRY descriptors[4]; LDT_ENTRY *Ldt=descriptors;
static BYTE memory[131072]; ULONG IntelBase=(ULONG)(ULONG_PTR)memory;
/* This selected-object fixture has no CCPU page tables; retain its existing
 * SIM32 seam. Real mapped instruction fetch is covered by the CCPU fixture. */
unsigned long c_getCR0(void) { return 0; }
unsigned long c_sas_memory_size(void) { return sizeof(memory); }
int c_sas_memory_type(unsigned long p) { (void)p; return 0; }
int xtrn2phy(unsigned long l, unsigned char a, unsigned long *p)
{ (void)a; *p=l; return 1; }
unsigned char *c_GetPhyAdd(unsigned long p) { return memory+p; }
static USHORT ss=16,cs=0x20;
static ULONG sp=0x100,ip=0x30;
static ULONG flags=0x4321,msw,mock_cr0,mappings,targets,dispatches,iret_reports;
static ULONG mock_eax,mock_ebp,ldt_publications,mock_cf;
static BOOL mapping_unavailable,selector_resolves,flat_mapping_unavailable;
USHORT CurrentAppFlags, DosxRmCodeSelector, LockedPMStackSel;
ULONG LockedPMStackCount;
ULONG PMLockOrigEIP,PMLockOrigSS,PMLockOrigESP,DosxFaultHandlerIret,DosxFaultHandlerIretd;
ULONG DosxIntHandlerIret,DosxIntHandlerIretd,DosxIret,DosxIretd;
/* Explicitly unreachable non-test object dependencies terminate rather than
 * pretending to implement unrelated DPMI services. */
#define UNREACHED_TYPED(result, name, parameters) \
    result name parameters { fprintf(stderr,"unexpected %s\n",#name); abort(); }
#define UNREACHED(name) UNREACHED_TYPED(void, name, (void))
/* The original TIB provider also owns printer callbacks. This fixture never
 * opens a printer or calls the kernel VDM service. Keep that boundary fatal. */
enum _VdmServiceClass;
UNREACHED_TYPED(LONG, NtVdmControl, (enum _VdmServiceClass service, PVOID data))
UNREACHED(getESI) UNREACHED(getEDI) UNREACHED(setECX) UNREACHED(setEDX)
UNREACHED(setEBP) UNREACHED(setESI) UNREACHED(setEDI)
UNREACHED(DpmiAllocateVirtualMemory) UNREACHED(RcErrorDialogBox) UNREACHED(TerminateVDM)
UNREACHED(getDX) UNREACHED(getBP) UNREACHED(getSI) UNREACHED(getDI)
UNREACHED(setAX) UNREACHED(setCX) UNREACHED(setDX) UNREACHED(getES) UNREACHED(getDS)
UNREACHED(setSTATUS) UNREACHED(setCR0)
UNREACHED(VdmInstallHardwareIntHandler) UNREACHED(VdmInstallSoftwareIntHandler)
UNREACHED(VdmInstallFaultHandler)
UNREACHED(mvdm_softpc_report_dpmi_iret16_state)
USHORT PMReflectorSeg, LdtMaxSel=sizeof(descriptors);
ULONG DosxHungAppExit, RmBopFe, DosxRMReflector;
void *Idt;
UNREACHED(setEBX) UNREACHED(PMInt2fHandler)
void WINAPI DbgBreakPoint(void){abort();}
USHORT getSTATUS(void){return (USHORT)flags;}
BOOL DbgBPInt(void){return FALSE;}
BOOL DbgTraceInt(void){return FALSE;}
BOOL DbgFault(ULONG number){(void)number;return FALSE;}
void *WINAPI VdmMapFlat(USHORT selector,ULONG offset,ULONG mode)
{
    (void)selector;(void)mode;
    if(flat_mapping_unavailable) return NULL;
    if(offset >= sizeof(memory)) abort();
    ++mappings;
    return memory + offset;
}

/* This fixture dispatches vector 14. The production CCPU fixture covers
 * instruction emulation for vectors 6 and 13. */
UNREACHED_TYPED(UCHAR, getAL, (void))
UNREACHED_TYPED(void, setAL, (UCHAR value))
UNREACHED_TYPED(ULONG, c_getCS_BASE, (void))
extern BOOL CheckEIP(ULONG);
static ULONG code_limit;
static USHORT code_ar;
ULONG c_getCS_LIMIT(void){if(!code_limit) abort(); return code_limit;}
USHORT c_getCS_AR(void){if(!code_limit) abort(); return code_ar;}
UNREACHED_TYPED(unsigned int, c_getCPL, (void))
UNREACHED_TYPED(int, c_getVM, (void))
UNREACHED_TYPED(void, IN8, (PULONG value, ULONG port))
UNREACHED_TYPED(void, IN16, (PULONG value, ULONG port))
UNREACHED_TYPED(void, IN32, (PULONG value, ULONG port))
UNREACHED_TYPED(void, OUT8, (ULONG port, ULONG value))
UNREACHED_TYPED(void, OUT16, (ULONG port, ULONG value))
UNREACHED_TYPED(void, OUT32, (ULONG port, ULONG value))
UNREACHED(ccpu386CompleteInstruction)
static ULONG fault_dispatch_reports, fault_stack_reports;
void mvdm_softpc_report_dpmi_fault_dispatch(ULONG number, ULONG error,
    USHORT handler_cs, ULONG handler_ip, USHORT active_cs, ULONG active_ip,
    USHORT active_ss, ULONG active_sp, ULONG frame32, USHORT source_cs, ULONG source_ip)
{
    (void)number;(void)error;(void)handler_cs;(void)handler_ip;(void)active_cs;
    (void)active_ip;(void)active_ss;(void)active_sp;(void)frame32;(void)source_cs;(void)source_ip;
    ++fault_dispatch_reports;
}
void mvdm_softpc_report_dpmi_fault_stack(const char *stage, USHORT saved_ss,
    ULONG saved_sp, USHORT active_ss, ULONG active_sp, const USHORT *words, ULONG count)
{
    (void)stage;(void)saved_ss;(void)saved_sp;(void)active_ss;(void)active_sp;(void)words;(void)count;
    ++fault_stack_reports;
}
USHORT getAX(void){return 1;} USHORT getBX(void){return 2;}
USHORT getCX(void){return 3;} USHORT getCS(void){return cs;}
USHORT getSS(void){return ss;} USHORT getSP(void){return (USHORT)sp;}
USHORT getIP(void){return (USHORT)ip;} ULONG getEIP(void){return ip;}
ULONG getEAX(void){return mock_eax;} ULONG getEBP(void){return mock_ebp;}
ULONG getEBX(void){return 0;} ULONG getECX(void){return 0;}
ULONG getEDX(void){return 0;} ULONG getESP(void){return sp;}
ULONG getEFLAGS(void){return flags;} ULONG getMSW(void){return msw;}
ULONG getCR0(void){return mock_cr0;}
void setEFLAGS(ULONG x){flags=x;} void setEAX(ULONG x){mock_eax=x;}
void setIF(ULONG x){flags=(flags & ~0x200u) | (x ? 0x200u : 0u);}
void setCF(ULONG x){mock_cf=x;} void setCS(USHORT x){cs=x;dispatches++;}
void setIP(USHORT x){ip=x;} void setEIP(ULONG x){ip=x;}
void setSP(USHORT x){sp=(sp & 0xffff0000u)|x;} void setESP(ULONG x){sp=x;}
void set_current_SP(ULONG x)
{
  if (descriptors[ss >> 3].HighWord.Bits.Default_Big) setESP(x);
  else setSP((USHORT)x);
}
void setSS(USHORT x){ss=x;}
void *Sim32pGetVDMPointer(ULONG address,ULONG mode){(void)address;(void)mode;mappings++;return mapping_unavailable ? NULL : memory;}
BOOL selector_outside_GDT_LDT(USHORT selector,ULONG *address)
{*address=0x1000;return (selector & ~3u)==0 || !selector_resolves;}
void mvdm_softpc_report_dpmi_swint(ULONG a,USHORT b,USHORT c,USHORT d,USHORT e,ULONG f)
{(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;}
void mvdm_softpc_report_dpmi_swint_target(ULONG a,USHORT b,ULONG c,USHORT d)
{(void)a;(void)b;(void)c;(void)d;targets++;}
void mvdm_softpc_report_dpmi_iret16(USHORT bits,USHORT a,USHORT b,USHORT c,USHORT d,ULONG e,ULONG f)
{(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;if(bits==32)++iret_reports;}
#define CHECK(x) do { if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;} }while(0)
int main(int argc, char **argv){
  unsigned mode, depth, order;
  if(argc==2 && !strcmp(argv[1],"--monitor-tib-layout"))
    return verify_monitor_tib_layout();
  Cpu40GdtShadowAddress=active_gdt=0x1000;
  active_ldt=TestDosxLdt;
  Idt=descriptors;
  if(argc==2 && !strcmp(argv[1],"--hardware-owner")) {
    msw=1; flags=0x302; sp=0x100; ip=0x30;
    Cpu40GdtShadowAddress=active_gdt=0x1000;
    active_ldt=TestDosxLdt;
    for(mode=0;mode<5;mode++) {
      Ldt=mode==0 ? NULL : descriptors;
      Idt=mode==1 ? NULL : descriptors;
      active_gdt=mode==2 ? 0x3000 : 0x1000;
      active_ldt=mode==3 ? 0x4000 : TestDosxLdt;
      if(mode==4) {
        Cpu40GdtShadowAddress=active_gdt=0;
        active_ldt=0;
      }
      CHECK(!DpmiHwIntHandler(8));
      CHECK(flags==0x302 && sp==0x100 && ip==0x30 && dispatches==0 &&
            LockedPMStackCount==0 && mappings==0);
    }
    puts("DPMI_HARDWARE_OWNER_OK absent_tables=2 changed_tables=2 unchanged_cpu=1 unbound=1");
    return 0;
  }
  if(argc==2 && !strcmp(argv[1],"--wow-signature-mode")) {
    msw=1; flags=0x23302; mock_eax=mock_ebp=0xf0f0f0f1u;
    CHECK(!DpmiSwIntHandler(0x2a));
    CHECK(ldt_publications==0 && mock_eax==0xf0f0f0f1u && flags==0x23302);
    msw=0; flags=0x3302;
    *(USHORT *)(memory+0x2a*4)=0x4567;
    *(USHORT *)(memory+0x2a*4+2)=0x1234;
    CHECK(DpmiSwIntHandler(0x2a));
    CHECK(cs==0x1234 && ip==0x4567 && sp==0xfa && flags==0x3002);
    CHECK(ldt_publications==0 && mock_eax==0xf0f0f0f1u);
    msw=1;
    flags=0x3302; mock_cf=1;
    CHECK(!DpmiSwIntHandler(0x2a));
    CHECK(ldt_publications==0 && mock_eax==0xf0f0f0f1u && mock_cf==1 && flags==0x3302);
    puts("DPMI_INT2A_MODE_OWNER_OK v86=declined real=ivt protected=declined");
    return 0;
  }
  if(argc==2 && !strcmp(argv[1],"--pm-fault-failure")) {
    for (mode=0;mode<2;++mode) {
      ULONG entry_flags=0x3302u | (mode ? 0x20000u : 0u);
      msw=1; flags=entry_flags; sp=0x200; ss=0x27; cs=0x37; ip=0x1234;
      DpmiFaultHandlers[14].CsSelector=0;
      CHECK(!DpmiFaultHandler(14,2));
      CHECK(flags==entry_flags && sp==0x200 && ss==0x27 && cs==0x37 && ip==0x1234);
      descriptors[1].HighWord.Bits.Pres=1; DpmiFaultHandlers[14].CsSelector=0x0f;
      for(depth=0;depth<2;++depth) {
        flags=entry_flags; sp=depth ? 0x21 : 0x200; ss=depth ? 0x17 : 0x27;
        cs=0x37; ip=0x1234; LockedPMStackSel=0x17; LockedPMStackCount=depth;
        descriptors[2].LimitLow=depth ? 0xffff : 1;
        CHECK(!DpmiFaultHandler(14,2));
        printf("DPMI_PM_FAULT_REJECT depth=%u flags=%lx ss=%x sp=%lx count=%lu\n",
               depth,flags,ss,sp,LockedPMStackCount);
        CHECK(flags==entry_flags && sp==(depth ? 0x21u : 0x200u) &&
              ss==(depth ? 0x17 : 0x27) && cs==0x37 && ip==0x1234 && LockedPMStackCount==depth);
      }
    }
    puts("DPMI_PM_FAULT_FAILURE_ROLLBACK_OK absent=1 first=1 nested=1");
    return 0;
  }
  if(argc==2 && strcmp(argv[1],"--pm-fault-vector14")==0) {
    msw=1; flags=0x3302; sp=0x200; ss=0x27; cs=0x37; ip=0x1234;
    descriptors[1].HighWord.Bits.Pres=1; descriptors[2].LimitLow=0xffff;
    LockedPMStackSel=0x17; LockedPMStackCount=0; CurrentAppFlags=0;
    DpmiFaultHandlers[14].CsSelector=0x0f; DpmiFaultHandlers[14].Eip=0x555;
    active_gdt+=8;
    CHECK(!DpmiFaultHandler(14, 2));
    CHECK(!mappings && !LockedPMStackCount && sp==0x200 && flags==0x3302);
    active_gdt=Cpu40GdtShadowAddress;
    flags|=0x20000;
    CHECK(!DpmiFaultHandler(14, 2));
    CHECK(!mappings && !LockedPMStackCount && sp==0x200 && flags==0x23302);
    flags=0x3302;
    CHECK(DpmiFaultHandler(14, 2));
    CHECK(flags==0x3002 && ss==0x17 && sp==0xfd0 && cs==0x0f && ip==0x555);
    CHECK(*(USHORT *)(memory+0xfd4)==2 && *(USHORT *)(memory+0xfd6)==0x1234 &&
          *(USHORT *)(memory+0xfd8)==0x37 && *(USHORT *)(memory+0xfda)==0x3302 &&
          *(USHORT *)(memory+0xfdc)==0x200 && *(USHORT *)(memory+0xfde)==0x27);
    /* Register and complete stack-image assertions above witness dispatch. */
    puts("DPMI_PM_VECTOR14_FRAME_OK");
    return 0;
  }
  if (argc != 1) return 2;
  msw=1; descriptors[2].LimitLow=0xffff; CHECK(!DpmiSwIntHandler(0x31)); CHECK(mappings==0 && flags==0x4321);
  descriptors[1].HighWord.Bits.Pres=1; DpmiInterruptHandlers[0x31].CsSelector=15;
  active_ldt+=8;
  CHECK(!DpmiSwIntHandler(0x31));
  CHECK(!mappings && !dispatches && sp==0x100 && flags==0x4321);
  active_ldt=TestDosxLdt;
  flags|=0x20000;
  CHECK(!DpmiSwIntHandler(0x31));
  CHECK(!mappings && !dispatches && sp==0x100 && flags==0x24321);
  flags=0x4321;
  CHECK(DpmiSwIntHandler(0x31)); CHECK(mappings==1 && dispatches==1);
  CHECK(sp==0xfa && *(USHORT *)(memory+0xfa)==0x30);
  msw=1; sp=2; descriptors[2].LimitLow=0xffff;
  CHECK(!DpmiSwIntHandler(0x31)); CHECK(sp==2 && dispatches==1);
  puts("DPMI_SWINT_SELECTED_OBJECT_OK absent=1 protected=1 stack_failure=1");
  msw=0;
  flags=0x4321; ss=16;
  /* NT4 PushInt selects frame width from the installed handler, independently
   * of the interrupted application's 16/32-bit flag. */
  descriptors[1].HighWord.Bits.Type=0x1a; /* present readable code, DPL 3 */
  descriptors[1].HighWord.Bits.Dpl=3;
  descriptors[2].HighWord.Bits.Type=0x12; /* writable stack data, DPL 3 */
  descriptors[2].HighWord.Bits.Dpl=3;
  descriptors[2].HighWord.Bits.Pres=1;
  for (order=0;order<8;++order) {
    mode=order ^ 2u;
    ULONG top=(mode & 4) ? 0x10100u : 0x100u;
    BOOL wide=(mode & 2) != 0;
    memset(memory,0,sizeof(memory));
    descriptors[2].LimitLow=0xffff;
    descriptors[2].HighWord.Bits.LimitHi=(mode & 4) ? 1 : 0;
    descriptors[2].HighWord.Bits.Default_Big=(mode & 4) != 0;
    descriptors[1].LimitLow=0xffff;
    descriptors[1].HighWord.Bits.LimitHi=1;
    descriptors[1].HighWord.Bits.Default_Big=1;
    ss=0x17;cs=0x27;sp=(mode & 4) ? top : (0xabcd0000u | top);
    ip=0x12345678;flags=0x202;msw=1;
    CurrentAppFlags=(USHORT)(mode & 1);
    DpmiInterruptHandlers[0x31].Flags=(USHORT)(wide ? 2 : 0);
    DpmiInterruptHandlers[0x31].Eip=0x14321;
    CHECK(DpmiSwIntHandler(0x31));
    if (wide) {
      CHECK(sp==((mode & 4) ? top-12 : (0xabcd0000u | (top-12))));
      CHECK(*(ULONG *)(memory+top-12)==0x12345678 &&
            *(ULONG *)(memory+top-8)==0x27 && *(ULONG *)(memory+top-4)==0x202 &&
            ip==0x14321);
    } else {
      CHECK(sp==((mode & 4) ? top-6 : (0xabcd0000u | (top-6))));
      CHECK(*(USHORT *)(memory+top-6)==0x5678 &&
            *(USHORT *)(memory+top-4)==0x27 && *(USHORT *)(memory+top-2)==0x202 &&
            ip==0x4321);
    }
    CHECK(cs==15);
  }
  memset(memory,0x5a,sizeof(memory));
  ss=0x17;cs=0x27;sp=8;ip=0x1234;flags=0x302;msw=1;
  descriptors[2].LimitLow=0xffff;descriptors[2].HighWord.Bits.LimitHi=0;
  descriptors[2].HighWord.Bits.Default_Big=0;
  CurrentAppFlags=0;DpmiInterruptHandlers[0x31].Flags=2;
  CHECK(!DpmiSwIntHandler(0x31));
  CHECK(sp==8 && cs==0x27 && ip==0x1234 && flags==0x302 && memory[0]==0x5a);
  flags=0x202;
  CurrentAppFlags=1;DpmiInterruptHandlers[0x31].Flags=0;
  CHECK(DpmiSwIntHandler(0x31));
  CHECK(sp==2 && *(USHORT *)(memory+2)==0x1234);
  puts("DPMI_SWINT_HANDLER_WIDTH_OK app=2 handler=2 stack=2");
  /* XP expands the inclusive segment limit before converting it to
   * the allowed top-of-stack offset. */
  ss=0x17;cs=0x27;sp=0x101;ip=0x1234;flags=0x202;msw=1;
  descriptors[2].HighWord.Bits.Default_Big=1;
  descriptors[2].HighWord.Bits.Type=0x12;
  descriptors[2].HighWord.Bits.Granularity=0;
  descriptors[2].HighWord.Bits.LimitHi=0;descriptors[2].LimitLow=0x100;
  DpmiInterruptHandlers[0x31].Flags=2;
  CHECK(DpmiSwIntHandler(0x31)); CHECK(sp==0xf5);
  ss=0x17;cs=0x27;sp=0x102;ip=0x1234;flags=0x202;
  CHECK(!DpmiSwIntHandler(0x31)); CHECK(sp==0x102);
  descriptors[2].HighWord.Bits.Type=0x16; /* expand-down */
  ss=0x17;cs=0x27;sp=0x10c;ip=0x1234;flags=0x202;
  CHECK(!DpmiSwIntHandler(0x31)); CHECK(sp==0x10c);
  ss=0x17;cs=0x27;sp=0x10d;ip=0x1234;flags=0x202;
  CHECK(DpmiSwIntHandler(0x31)); CHECK(sp==0x101);
  descriptors[2].HighWord.Bits.Type=0x12;
  descriptors[2].HighWord.Bits.Granularity=1;descriptors[2].LimitLow=0x10;
  ss=0x17;cs=0x27;sp=0x11000;ip=0x1234;flags=0x202;
  CHECK(DpmiSwIntHandler(0x31)); CHECK(sp==0x10ff4);
  ss=0x17;cs=0x27;sp=0x11001;ip=0x1234;flags=0x202;
  CHECK(!DpmiSwIntHandler(0x31)); CHECK(sp==0x11001);
  descriptors[2].HighWord.Bits.LimitHi=15;descriptors[2].LimitLow=0xffff;
  ss=0x17;cs=0x27;sp=0x11000;ip=0x1234;flags=0x202;
  CHECK(DpmiSwIntHandler(0x31)); CHECK(sp==0x10ff4);
  descriptors[2].HighWord.Bits.LimitHi=0;
  descriptors[2].HighWord.Bits.Granularity=0;
  puts("DPMI_SWINT_STACK_LIMIT_OK normal=2 expand=2 granular=2");
  ss=0x17;cs=0x27;sp=0x100;ip=0x1234;flags=0x302;msw=1;
  flat_mapping_unavailable=TRUE;
  CHECK(!DpmiSwIntHandler(0x31));
  CHECK(sp==0x100 && cs==0x27 && ip==0x1234 && flags==0x302);
  flat_mapping_unavailable=FALSE;
  puts("DPMI_SWINT_NULL_FLAT_NO_DISPATCH_OK");
  /* Real selected fault-return body, with controlled register and memory
   * boundaries. Different stack descriptor sizes select SP versus ESP. */
  for (mode=0;mode<2;++mode) for (depth=1;depth<=2;++depth) {
    ULONG offset=mode ? 0x10020u : 0x20u;
    memset(memory,0,sizeof(memory));
    *(ULONG *)(memory+offset+4)=0x12345678u;
    *(ULONG *)(memory+offset+8)=0x2345u;
    *(ULONG *)(memory+offset+12)=0x202u;
    *(ULONG *)(memory+offset+16)=0x87654321u;
    *(USHORT *)(memory+offset+20)=0x37u;
    descriptors[2].HighWord.Bits.Default_Big=mode;
    ss=16;sp=0x10020u;ip=0;cs=0;flags=0;
    LockedPMStackCount=(USHORT)depth;
    PMLockOrigEIP=0xabcdu;PMLockOrigSS=0x18u;PMLockOrigESP=0x200u;
    DpmiFaultHandlerIret32();
    CHECK(LockedPMStackCount==depth-1 && ip==0x12345678u && cs==0x2345u &&
          flags==0x202u && sp==0x87654321u && ss==0x37u);
  }
  puts("DPMI_FAULT_IRET32_SELECTED_OBJECT_OK stacks=2 nesting=2 registers=full");
  /* Nested return retains the locked stack; the last return constructs the
   * original 32-bit EIP/CS/EFLAGS frame on the restored application stack. */
  for (mode=0;mode<2;++mode) for (depth=1;depth<=2;++depth) {
    ULONG offset=mode ? 0x10020u : 0x20u;
    ULONG original=mode ? 0x10180u : 0x180u;
    memset(memory,0,sizeof(memory));
    *(ULONG *)(memory+offset+4)=0x2345u;
    *(ULONG *)(memory+offset+8)=0x202u;
    descriptors[2].HighWord.Bits.Default_Big=mode;
    descriptors[3].HighWord.Bits.Default_Big=mode;
    descriptors[3].HighWord.Bits.LimitHi=1;
    descriptors[3].LimitLow=0xffff;
    ss=16;sp=0x10020u;ip=0;cs=0;flags=0;
    CurrentAppFlags=1;LockedPMStackCount=(USHORT)depth;
    PMLockOrigEIP=0xabcdef80u;PMLockOrigSS=0x18u;PMLockOrigESP=original;
    DosxIretd=0x24680042u;
    DpmiIntHandlerIret32();
    CHECK(LockedPMStackCount==depth-1 && cs==0x2468u && ip==0x42u);
    if(depth==1){
      CHECK(ss==0x18u && sp==original-12u);
      CHECK(*(ULONG *)(memory+original-12u)==0xabcdef80u &&
            *(ULONG *)(memory+original-8u)==0x2345u &&
            *(ULONG *)(memory+original-4u)==0x202u);
    } else CHECK(ss==16 && sp==0x10020u);
  }
  /* Increment is the last byte offset, not the instruction length. */
  ip=0x10000fffu; code_limit=0x1000;
  CHECK(CheckEIP(1) && !CheckEIP(2));
  code_ar=0x4000;
  CHECK(!CheckEIP(0));
  ip=0xfffffffeu; code_limit=0xffffffffu;
  CHECK(CheckEIP(1) && !CheckEIP(2));
  puts("DPMI_IP_LIMIT_OK");
  /* Each return case above checks the restored registers and full frame. */
  puts("DPMI_INT_IRET32_SELECTED_OBJECT_OK stacks=2 nesting=2 frame=full");
  return 0;
}
