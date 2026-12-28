#include <stdint.h>
#include <stdlib.h>
#include <windows.h>
#include <dpmi.h>
#include <insignia.h>
#include <host_def.h>
#include <xt.h>
#include <ios.h>
#include <vint.h>
#include "ntvdm-exe/session/session.h"
#include "ntvdm-exe/softpc/mvdm_softpc_guest_memory.h"
#include "compat/include/mvdm_softpc_ccpu_wait.h"
#include "compat/worker/mvdm_firmware_interface.h"
#include "compat/vm/mvdm_vm_bridge_interface.h"
#include "compat/include/mvdm_softpc_wow_page_domain.h"

/* Formal original CCPU/SAS providers, not replacement decode/reset bodies. */
extern void *setup_global_data_ptr(void);
extern void setup_vga_globals(void);
extern void sas_init(uint32_t);
extern void sas_term(void);
extern void c_cpu_init(void);
extern void c_cpu_simulate(void);
extern void c_cpu_interrupt(int, unsigned short);
extern uint32_t c_cpu_q_ev_get_count(void);
extern void c_setIP(unsigned short);
extern void c_setSI(unsigned short);
extern ULONG c_getEAX(void), c_getEFLAGS(void);
extern void c_setEFLAGS(ULONG);
extern unsigned short c_getIP(void);
extern unsigned short c_getAX(void);
extern unsigned short c_getBX(void);
extern void c_setBX(unsigned short);
extern void c_sas_stores(uint32_t, unsigned char *, uint32_t);
extern unsigned char *c_GetPhyAdd(uint32_t);
extern int debug_exception_pending;
extern BOOL doing_contributory;
extern void ica0_init(void), ica1_init(void);
extern void InitializeIcaLock(void);
extern int ica_intack(uint32_t *hook);
extern uint32_t CCPU_DR[8], CCPU_GR[8];
extern void MOV_DR(uint32_t, uint32_t);
extern void ccpu_restore_debug_context(const uint32_t *, BOOL);
extern void c_setGDT_BASE_LIMIT(uint32_t, uint16_t);
extern void c_setLDT_SELECTOR(uint16_t), c_setLDT_BASE_LIMIT(uint32_t, uint32_t);
extern void c_setIDT_BASE_LIMIT(uint32_t, uint16_t);
extern void c_setTR_SELECTOR(uint16_t);
extern void c_setTR_BASE_LIMIT_AR(uint32_t, uint32_t, uint16_t);
extern int c_setCS(uint16_t);
extern int c_setSS(uint16_t);
extern int c_setDS(uint16_t);
extern int c_setES(uint16_t);
extern int c_setFS(uint16_t);
extern unsigned short c_getBP(void);
extern void c_setSP(uint16_t);
extern void c_setCR3(uint32_t);
extern void c_setCR0(uint32_t);
extern uint32_t c_getCR0(void);
extern void c_setPG(int);
extern void c_setPE(int);
extern void c_sas_enable_20_bit_wrapping(void),c_sas_disable_20_bit_wrapping(void);

static void report(const char *text)
{
    DWORD written;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), text, lstrlenA(text), &written, NULL);
}

extern void c_setCPL(int), c_setIOPL(int), c_setIF(int);
extern void c_setESP(ULONG);
extern uint32_t c_getEIP(void);
extern void ica_outb(uint32_t, unsigned char), ica_hw_interrupt(uint32_t,uint32_t,int);
extern long VdmInstallFaultHandler(void *), VdmInstallHardwareIntHandler(void *);
extern unsigned long DelayIrqLine;
extern void OUT8(uint32_t,uint32_t);
extern void ica_inb(uint32_t,unsigned char *);
extern BOOL host_exint_hook(long,long);
extern unsigned char c_getAL(void);
static int test_case;
extern void do_intrupt(unsigned short, BOOL, BOOL, unsigned short);
static volatile uint32_t test_fault, test_irq;
static volatile uint32_t frame_fault_eip, test_fault_vector, test_fault_error;

static unsigned io_reads, wrong_string_write;
static void probe_read(io_addr port, half_word *value) { (void)port; ++io_reads; *value=0xa5; }

static BOOL test_sti_fault(unsigned long vector, unsigned long error) {
    test_fault_vector=vector; test_fault_error=error; ++test_fault; return FALSE;
}
extern void c_setEIP(uint32_t);
extern void c_setRF(IBOOL);
extern IBOOL c_getCF(void);
extern BOOL DpmiSetDebugRegisters(PULONG);
static void debug_broadcast_out(io_addr port, half_word value) {
    ULONG registers[6]={0xf1002,0,0,0,0,1};
    (void)port; (void)value;
    if (DpmiSetDebugRegisters(test_case==115 ? NULL : registers)!=(test_case!=115)) ++wrong_string_write;
}

static BOOL probe_debug_fault(unsigned long vector, unsigned long error) {
    (void)error;if(vector!=1)return FALSE;
    ++test_fault;frame_fault_eip=c_getEIP();c_setEIP(test_case==116 ? 0x1004 : test_case>=113 ? 0x1003 : test_case>=109 ? 0x1001 : test_case==47 ? 0x101d : test_case==46 ? 0x101a : 0x1019);return TRUE;
}
static int restored_debug_execution(void) {
    unsigned char gdt[40]={0}, program[]={0x43,0xb8,0xef,0xbe,0xd6,0xfe};
    uint32_t registers[6]={0xf1000,0,0,0,0,0};
    *(uint32_t *)(gdt+0x18)=0x0000ffffu;*(uint32_t *)(gdt+0x1c)=0x0000fa0fu;
    *(uint32_t *)(gdt+0x20)=0x0000ffffu;*(uint32_t *)(gdt+0x24)=0x0000f300u;
    c_cpu_init();CopyMemory(c_GetPhyAdd(0x1000),gdt,sizeof(gdt));
    CopyMemory(c_GetPhyAdd(0xf1000),program,sizeof(program));
    c_setGDT_BASE_LIMIT(0x1000,sizeof(gdt)-1);c_setPE(1);c_setCPL(3);
    c_setCS(0x1b);c_setSS(0x23);c_setDS(0x23);c_setSP(0x800);
    c_setBX(0);c_setEIP(0x1000);test_fault=frame_fault_eip=0;
    if(test_case==109 || test_case==111 || test_case==117) registers[5]=1;
    if(test_case==111) c_setRF(1);
    ccpu_restore_debug_context(registers,test_case==110);
    if(test_case==117) {
        const unsigned char reset_program[]={0xb8,0xef,0xbe,0xd6,0xfe};
        CopyMemory(c_GetPhyAdd(0xffff0),reset_program,sizeof(reset_program));
        c_cpu_interrupt(0,0);
    }
    VdmInstallFaultHandler((void *)probe_debug_fault);
    c_cpu_simulate();VdmInstallFaultHandler(NULL);MOV_DR(7,0);
    {char line[120];wsprintfA(line,"RESTORED_DEBUG case=%d fault=%lu eip=%lx bx=%04x\n",test_case,test_fault,frame_fault_eip,c_getBX());report(line);}
    if(test_case==111 || test_case==112)
        return test_fault==0 && c_getBX()==1 && c_getAX()==0xbeef;
    if(test_case==117) return !test_fault && c_getBX()==0 && c_getAX()==0xbeef;
    return test_fault==1 && frame_fault_eip==0x1000 && c_getBX()==0 && c_getAX()==0xbeef;
}
static int broadcast_debug_execution(void) {
    unsigned char gdt[40]={0}, program[]={0xe6,0x80,0x43,0xb8,0xef,0xbe,0xd6,0xfe};
    half_word adapter=IO_MAX_NUMBER_ADAPTORS-1;
    c_cpu_init();io_init();io_define_outb(adapter,debug_broadcast_out);
    io_connect_port((io_addr)0x80,adapter,IO_WRITE);
    *(uint32_t *)(gdt+0x18)=0x0000ffffu;*(uint32_t *)(gdt+0x1c)=0x00009a0fu;
    *(uint32_t *)(gdt+0x20)=0x0000ffffu;*(uint32_t *)(gdt+0x24)=0x00009300u;
    CopyMemory(c_GetPhyAdd(0x1000),gdt,sizeof(gdt));
    CopyMemory(c_GetPhyAdd(0xf1000),program,sizeof(program));
    c_setGDT_BASE_LIMIT(0x1000,sizeof(gdt)-1);c_setPE(1);c_setCPL(0);
    c_setCS(0x18);c_setSS(0x20);c_setDS(0x20);c_setSP(0x800);
    if(test_case>=114) {
        ULONG registers[6]={0xf1002,0,0,0,0,1};
        CopyMemory(c_GetPhyAdd(0x300),registers,sizeof(registers));
        c_setSI(test_case==115 ? 0xfff0 : 0x300);
    }
    c_setEIP(0x1000);c_setBX(0);
    test_fault=frame_fault_eip=wrong_string_write=0;
    VdmInstallFaultHandler((void *)probe_debug_fault);
    c_cpu_simulate();VdmInstallFaultHandler(NULL);MOV_DR(7,0);
    {char line[120];wsprintfA(line,"BROADCAST_DEBUG fault=%lu eip=%lx bx=%04x\n",test_fault,frame_fault_eip,c_getBX());report(line);}
    if(test_case==115) return !wrong_string_write && !test_fault && c_getBX()==1;
    return !wrong_string_write && test_fault==1 && frame_fault_eip==0x1002 && c_getBX()==0;
}

extern unsigned short c_getSI(void),c_getDI(void),c_getCX(void);

/* NT4 VdmUserCr0MapIn/Out preserve each guest-visible EM/MP pair. */

/* Original host instruction reads set accessed on a page-table walk. */

/* NT4 increments the linear instruction pointer modulo 32 bits. */

/* OpcodeGenericPrefix permits instruction length through 128 before dispatch. */

/* A code selector's translated base does not establish a linear host alias
 * for an independently remapped later code page. */
/* Establish the same table identity that DOSX initialization publishes. */
enum { TestDosxTableBytes=0x1fff*sizeof(LDT_ENTRY), TestDosxLdt=0x2000+TestDosxTableBytes };
static void bind_test_dosx_context(void)
{
    extern ULONG Cpu40GdtShadowAddress;
    extern ULONG c_getGDT_BASE(void);
    extern void *Idt;
    if (!c_getGDT_BASE()) c_setGDT_BASE_LIMIT(0x2000,0xff);
    Cpu40GdtShadowAddress=c_getGDT_BASE();
    c_setLDT_BASE_LIMIT(Cpu40GdtShadowAddress+TestDosxTableBytes,39);
    Idt=c_GetPhyAdd(0x9000);
}
extern BOOL DpmiFaultHandler(ULONG,ULONG);

static int dpmi_remapped_code_page(void) {
    unsigned char ldt[40]={0}; ULONG *pte=(ULONG *)c_GetPhyAdd(0x5000);
    unsigned j, mode=test_case>=99 ? test_case-6 : test_case>=96 ? test_case-3 : test_case; BOOL handled;
    ULONG expected_cr0;
    BOOL negative=(test_case>=104 && test_case<=106);
    BOOL cr_case=(test_case>=150 && test_case<=153) || test_case==155 || test_case==156;
    BOOL cr_write=(test_case==155 || test_case==156);
    extern ULONG IntelBase;
    extern LDT_ENTRY *Ldt;
    extern USHORT DosxRmCodeSelector;
    extern BOOL DpmiEmulateInstruction(void), DpmiFaultHandler(ULONG, ULONG);
    extern void c_setEAX(ULONG);
    if (cr_case) { mode=(test_case & 1) ? 95 : 93; negative=test_case>=152 && !cr_write; }
    if (negative && !cr_case) mode=test_case==104 ? 93 : test_case==105 ? 94 : 95;
    c_cpu_init(); c_setEAX(0);
    ZeroMemory(c_GetPhyAdd(0x6000),3);
    *c_GetPhyAdd(0xf0fff)=0;
    ZeroMemory(c_GetPhyAdd(0xf1000),3);
    *(uint32_t *)(ldt+0x18)=0x0000ffffu; *(uint32_t *)(ldt+0x1c)=0x0000fa0fu;
    *(uint32_t *)(ldt+0x20)=0x0000ffffu; *(uint32_t *)(ldt+0x24)=0x0000f300u;
    if (test_case==98) *(USHORT *)(ldt+0x18)=0x1000; /* Last legal byte is the GS operand. */
    CopyMemory(c_GetPhyAdd(TestDosxLdt),ldt,sizeof(ldt)); ZeroMemory(c_GetPhyAdd(0x4000),0x2000);
    *(ULONG *)c_GetPhyAdd(0x4000)=0x5007; for(j=0;j<512;j++)pte[j]=(j<<12)|7;
    pte[0xf1]=mode==94 ? 0xf1007 : 0x6007; *c_GetPhyAdd(0xf1000)=0x90;
    if(mode==95) { *c_GetPhyAdd(0xf0fff)=0x8e; *c_GetPhyAdd(0x6000)=test_case==98 ? 0xe8 : 0xe0; }
    else { unsigned long code=mode==94 ? 0xf1000 : 0x6000;
        *c_GetPhyAdd(code)=0x8e; *c_GetPhyAdd(code+1)=0xe0; }
    if(negative) {
        if(mode==95) { *c_GetPhyAdd(0x6000)=0x90; *c_GetPhyAdd(0xf1000)=0xe0; }
        else { *c_GetPhyAdd(mode==94 ? 0xf1000 : 0x6000)=0x90;
            if(mode==93) { *c_GetPhyAdd(0xf1000)=0x8e; *c_GetPhyAdd(0xf1001)=0xe0; } }
    }
    if (cr_case) {
        unsigned long first=mode==95 ? 0xf0fff : 0x6000;
        unsigned long second=mode==95 ? 0x6000 : 0x6001;
        unsigned long third=mode==95 ? 0x6001 : 0x6002;
        *c_GetPhyAdd(first)=0x0f;
        *c_GetPhyAdd(second)=negative ? 0x21 : (cr_write ? 0x22 : 0x20);
        *c_GetPhyAdd(third)=0xc0;
        if (mode==93) {
            *c_GetPhyAdd(0xf1000)=0x0f; *c_GetPhyAdd(0xf1001)=0x20;
            *c_GetPhyAdd(0xf1002)=0xc0;
        } else { *c_GetPhyAdd(0xf1000)=0x20; *c_GetPhyAdd(0xf1001)=0xc0; }
    }
    c_setLDT_SELECTOR(0x28); c_setLDT_BASE_LIMIT(TestDosxLdt,sizeof(ldt)-1);
    c_setPE(1); c_setCPL(3); c_setCS(0x1f); c_setSS(0x27); c_setIOPL(0); c_setEIP(mode==95 ? 0xfff : 0x1000);
    IntelBase=(ULONG)(ULONG_PTR)c_GetPhyAdd(0); Ldt=(LDT_ENTRY *)c_GetPhyAdd(TestDosxLdt);
    bind_test_dosx_context(); DosxRmCodeSelector=0x1f;
    c_setCR3(0x4000); c_setPG(1); expected_cr0=c_getCR0();
    if(cr_write) c_setEAX(expected_cr0 ^ 4u);
    if(test_case>=99 && !negative && !cr_case) {
        VdmInstallFaultHandler((void *)DpmiFaultHandler);
        handled=host_exint_hook(13,0); VdmInstallFaultHandler(NULL);
    } else handled=test_case>=96 && !negative && !cr_case ? DpmiFaultHandler(13,0) : DpmiFaultHandler(13,0);
    if(cr_write && c_getCR0()!=(expected_cr0 ^ 4u)) { c_setPG(0); return 0; }
    c_setPG(0);
    {char line[120];wsprintfA(line,"DPMI_REMAPPED_CODE handled=%d eip=%08lx\n",handled,c_getEIP());report(line);}
    if(negative) return !handled && c_getEIP()==(mode==95 ? 0xfff : 0x1000);
    if(cr_case && !cr_write && c_getEAX()!=expected_cr0) return 0;
    return handled && c_getEIP()==(mode==95 ? (cr_case ? 0x1002 : 0x1001) : (cr_case ? 0x1003 : 0x1002));
}
/* A missing second page must not combine the corrected first opcode with
 * operands taken from the older contiguous SIM32 alias. */
static int dpmi_remapped_decode_fallback(void) {
    unsigned char ldt[40]={0}; ULONG *pte=(ULONG *)c_GetPhyAdd(0x5000);
    unsigned j; BOOL handled;
    extern ULONG IntelBase;
    extern LDT_ENTRY *Ldt;
    extern USHORT DosxRmCodeSelector;
    extern BOOL DpmiEmulateInstruction(void);
    c_cpu_init(); *(uint32_t *)(ldt+0x18)=0x0000ffffu; *(uint32_t *)(ldt+0x1c)=0x0000fa0fu;
    *(uint32_t *)(ldt+0x20)=0x0000ffffu; *(uint32_t *)(ldt+0x24)=0x0000f300u;
    CopyMemory(c_GetPhyAdd(TestDosxLdt),ldt,sizeof(ldt)); ZeroMemory(c_GetPhyAdd(0x4000),0x2000);
    *(ULONG *)c_GetPhyAdd(0x4000)=0x5007; for(j=0;j<512;j++) pte[j]=(j<<12)|7;
    pte[0xf1]=0x6007; pte[0xf2]=0;
    *c_GetPhyAdd(0x6fff)=0x0f; *c_GetPhyAdd(0xf1fff)=0x90;
    *c_GetPhyAdd(0xf2000)=0x20; *c_GetPhyAdd(0xf2001)=0xc0;
    c_setLDT_SELECTOR(0x28); c_setLDT_BASE_LIMIT(TestDosxLdt,sizeof(ldt)-1);
    c_setPE(1); c_setCPL(3); c_setCS(0x1f); c_setSS(0x27); c_setIOPL(0); c_setEIP(0x1fff);
    IntelBase=(ULONG)(ULONG_PTR)c_GetPhyAdd(0); Ldt=(LDT_ENTRY *)c_GetPhyAdd(TestDosxLdt);
    bind_test_dosx_context(); DosxRmCodeSelector=0x1f;
    c_setCR3(0x4000); c_setPG(1); handled=DpmiFaultHandler(13,0); c_setPG(0);
    report(handled ? "DPMI_DECODE_FALLBACK mixed-path\n" : "DPMI_DECODE_FALLBACK original-path\n");
    return !handled && c_getEIP()==0x1fff;
}
/* A changed descriptor selects a nonpresent decoder page after the CPU has
 * fetched the original #UD instruction through its cached CS descriptor. */
static BOOL dpmi_decode_page_fault(unsigned long vector, unsigned long error) {
    extern BOOL DpmiFaultHandler(ULONG, ULONG);
    if(vector==6 || (test_case==108 && vector==13)) {
        BOOL handled=DpmiFaultHandler(vector,error);
        if(!handled) c_setEIP(test_case==108 ? c_getEIP()+1 : 0x1002);
        return TRUE;
    }
    if(vector==14) {
        char line[140];
        ++test_fault;
        wsprintfA(line,"DPMI_NESTED_FETCH vector=%lu eip=%08lx flags=%08lx\n",vector,c_getEIP(),c_getEFLAGS());
        report(line);
        c_setEIP(test_case==108 ? c_getEIP()+1 : 0x1002);
        return TRUE;
    }
    if(test_case==108 && vector==8) {
        ++test_irq;
        report("DPMI_NESTED_SECOND vector=8\n");
        c_setEIP(0x1002);
        return TRUE;
    }
    return FALSE;
}
static int dpmi_faulting_decode_page(void) {
    unsigned char gdt[40]={0}, program[]={0x0f,0x0b,0xb8,0xef,0xbe,0xd6,0xfe,0};
    ULONG *pte=(ULONG *)c_GetPhyAdd(0x5000); unsigned i;
    extern ULONG IntelBase;
    extern LDT_ENTRY *Ldt;
    extern BOOL doing_contributory;
    c_cpu_init();
    if(test_case==108) { program[0]=0xec; program[1]=0xec; program[2]=0xb8;
        program[3]=0xef; program[4]=0xbe; program[5]=0xd6; program[6]=0xfe; }
    *(uint32_t *)(gdt+0x18)=0x0000ffffu; *(uint32_t *)(gdt+0x1c)=0x0000fa0fu;
    *(uint32_t *)(gdt+0x20)=0x0000ffffu; *(uint32_t *)(gdt+0x24)=0x0000f300u;
    CopyMemory(c_GetPhyAdd(0x3000),gdt,sizeof(gdt));
    CopyMemory(c_GetPhyAdd(0xf1000),program,sizeof(program));
    ZeroMemory(c_GetPhyAdd(0x4000),0x2000); *(ULONG *)c_GetPhyAdd(0x4000)=0x5007;
    for(i=0;i<512;i++)pte[i]=(i<<12)|7;
    pte[0x21]=0;
    c_setGDT_BASE_LIMIT(0x3000,sizeof(gdt)-1); c_setPE(1); c_setCPL(3);
    c_setCS(0x1b); c_setSS(0x23); c_setIOPL(0); c_setIF(1); c_setEIP(0x1000);
    *(uint32_t *)c_GetPhyAdd(0x301c)=0x0000fa02u;
    IntelBase=(ULONG)(ULONG_PTR)c_GetPhyAdd(0); bind_test_dosx_context();
    Ldt=(LDT_ENTRY *)c_GetPhyAdd(0x3000);
    c_setCR3(0x4000); c_setPG(1); test_fault=0; test_irq=0;
    VdmInstallFaultHandler((void *)dpmi_decode_page_fault);
    c_cpu_simulate(); VdmInstallFaultHandler(NULL); c_setPG(0);
    {char line[150];wsprintfA(line,"DPMI_NESTED_RESULT faults=%lu doubles=%lu ax=%04x flags=%08lx contributory=%d\n",test_fault,test_irq,c_getAX(),c_getEFLAGS(),doing_contributory);report(line);}
    return c_getAX()==0xbeef;
}
/* The NT4 protected dispatcher is not the V86 #GP dispatcher. */
static int monitor_v86_mode_boundary(void) {
    unsigned char ldt[40]={0}; ULONG before_flags; int handled; extern void c_setVM(int);
    c_cpu_init(); InitializeIcaLock(); ica0_init(); ica1_init();
    *(uint32_t *)(ldt+0x18)=0x0000ffffu; *(uint32_t *)(ldt+0x1c)=0x0000fa01u;
    CopyMemory(c_GetPhyAdd(0x3000),ldt,sizeof(ldt));
    c_setLDT_SELECTOR(0x28); c_setLDT_BASE_LIMIT(0x3000,sizeof(ldt)-1);
    c_setPE(1); c_setVM(1); c_setCPL(3);
    c_setCS(0x1f); c_setIP(0x0100); c_setIOPL(0); c_setIF(1);
    *c_GetPhyAdd(0x2f0)=test_case==102 ? 0xfa : 0xfb;
    *c_GetPhyAdd(0x10100)=test_case==102 ? 0xfa : 0xfb;
    *(ULONG *)c_GetPhyAdd(0x714)=0x200; before_flags=c_getEFLAGS(); test_fault=0;
    VdmInstallFaultHandler((void *)test_sti_fault); handled=host_exint_hook(13,0);
    VdmInstallFaultHandler(NULL);
    {char line[150];wsprintfA(line,"MONITOR_V86 case=%d handled=%d fault=%lu ip=%lx flags=%lx state=%lx\n",test_case,handled,test_fault,c_getEIP(),c_getEFLAGS(),*(ULONG *)c_GetPhyAdd(0x714));report(line);}
    return !handled && test_fault==1 && c_getEIP()==0x100 &&
        c_getEFLAGS()==before_flags && *(ULONG *)c_GetPhyAdd(0x714)==0x200;
}
extern void BlockWOWIdle(BOOL);

#pragma pack(push,1)
typedef struct { USHORT cs, flags; ULONG eip; } SWINT_HANDLER;
#pragma pack(pop)
extern SWINT_HANDLER DpmiInterruptHandlers[256];
typedef struct { USHORT cs, ss; ULONG eip, esp, flags; } FAULT_HANDLER;
extern FAULT_HANDLER DpmiFaultHandlers[32];
extern USHORT LockedPMStackSel;
extern ULONG LockedPMStackCount;
extern LDT_ENTRY *Ldt;
extern ULONG IntelBase;
extern USHORT CurrentAppFlags;
extern BOOL DpmiSwIntHandler(ULONG);
extern BOOL host_swint_hook(long);
extern long VdmInstallSoftwareIntHandler(void *);
extern void c_setVM(int), c_setEAX(ULONG), c_setEBP(ULONG), c_setEBX(ULONG);
extern USHORT c_getCS(void), c_getSS(void), c_getSP(void);
extern void INTx(ULONG);
extern void ZFRSRVD(ULONG);
static BOOL swint_origin_probe(ULONG vector) {test_irq=vector; return TRUE;}

/* The original hook delegates to its registered fault owner. The CPU
 * retains guest IDT and I/O bitmap enforcement when the fault is declined. */
static int protected_monitor_ownership(void) {
    unsigned char gdt[40]={0};
    const unsigned char gate[8]={0x00,0x11,0x1b,0x00,0x00,0x86,0x00,0x00};
    unsigned char faulting[]={0xe4,0x80,0xb8,0xad,0xde,0xd6,0xfe};
    const unsigned char target[]={0xbb,0xef,0xbe,0xd6,0xfe};
    const int adapter=23;
    BOOL handled,ok; char line[160];
    c_cpu_init();io_init();io_define_inb(adapter,probe_read);
    io_connect_port((io_addr)(test_case>=171 ? 0x60 : 0x80),adapter,IO_READ_WRITE);
    if(test_case>=171)faulting[1]=0x60;
    *(ULONG *)(gdt+0x18)=0x0000ffffu;*(ULONG *)(gdt+0x1c)=0x0000fa0fu;
    *(ULONG *)(gdt+0x20)=0x0000ffffu;*(ULONG *)(gdt+0x24)=0x0000f300u;
    CopyMemory(c_GetPhyAdd(0x1000),gdt,sizeof(gdt));
    CopyMemory(c_GetPhyAdd(0xf1000),faulting,sizeof(faulting));
    CopyMemory(c_GetPhyAdd(0xf1100),target,sizeof(target));
    CopyMemory(c_GetPhyAdd(0x9000+13*8),gate,sizeof(gate));
    c_setGDT_BASE_LIMIT(0x1000,sizeof(gdt)-1);c_setIDT_BASE_LIMIT(0x9000,13*8+7);
    c_setPE(1);c_setCPL(3);c_setCS(0x1b);c_setSS(0x23);c_setSP(0x800);
    c_setIOPL(0);c_setIF(1);c_setIP(0x1000);c_setBX(0);c_setTR_SELECTOR(0);
    if(test_case>=171) {
        /* Match the observed Win3.1 boundary: an actual 386 TSS contains
         * the I/O bitmap and bit zero of its port-60 byte denies access. */
        ZeroMemory(c_GetPhyAdd(0xa000),0x200);
        *(USHORT *)c_GetPhyAdd(0xa066)=0x68;
        *c_GetPhyAdd(0xa074)=(test_case==171 ? 1 : 0);
        c_setTR_SELECTOR(0x28);c_setTR_BASE_LIMIT_AR(0xa000,0x1ff,0x8b);
    }
    io_reads=0;test_fault=0;VdmInstallFaultHandler(NULL);
    if(test_case==169) {
        /* Registration delegates the exception unchanged. It does not grant
         * an extra instruction emulator permission to consume the fault. */
        VdmInstallFaultHandler((void *)test_sti_fault);
        handled=host_exint_hook(13,0);
        ok=!handled && test_fault==1 && test_fault_vector==13 &&
            test_fault_error==0 && io_reads==0 && c_getEIP()==0x1000;
        VdmInstallFaultHandler(NULL);c_setIP(0x1000);io_reads=0;
        handled=host_exint_hook(13,0);
        ok=ok && !handled && io_reads==0 && c_getEIP()==0x1000;
    } else if(test_case==168) {
        handled=host_exint_hook(13,0);
        ok=!handled && io_reads==0 && c_getEIP()==0x1000;
    } else {
        /* Run the real CCPU fault path and require the guest IDT handler,
         * rather than the port device, to receive the denied instruction. */
        c_cpu_simulate();
        if(test_case==172)ok=c_getBX()==0 && io_reads==1 && c_getSP()==0x800;
        else ok=c_getBX()==0xbeef && io_reads==0 && c_getSP()==0x7f8;
    }
    wsprintfA(line,"PROTECTED_MONITOR_OWNERSHIP case=%d pass=%d reads=%u bx=%x sp=%x\n",
        test_case,ok,io_reads,c_getBX(),c_getSP());report(line);return ok;
}

static int protected_fault_decline_cpu(void) {
    unsigned char gdt[40]={0};
    const unsigned char gate[8]={0x00,0x11,0x1b,0x00,0x00,0x86,0x00,0x00};
    const unsigned char faulting[]={0xf7,0xf3,0xd6,0xfe};
    const unsigned char target[]={0xbb,0xef,0xbe,0xd6,0xfe};
    BOOL ok; char line[140];
    extern BOOL DpmiFaultHandler(ULONG,ULONG);
    c_cpu_init();
    *(ULONG *)(gdt+0x18)=0x0000ffffu; *(ULONG *)(gdt+0x1c)=0x0000fa0fu;
    *(ULONG *)(gdt+0x20)=0x0000ffffu; *(ULONG *)(gdt+0x24)=0x0000f300u;
    CopyMemory(c_GetPhyAdd(0x1000),gdt,sizeof(gdt));
    CopyMemory(c_GetPhyAdd(0x9000),gate,sizeof(gate));
    CopyMemory(c_GetPhyAdd(0xf1000),faulting,sizeof(faulting));
    CopyMemory(c_GetPhyAdd(0xf1100),target,sizeof(target));
    c_setGDT_BASE_LIMIT(0x1000,sizeof(gdt)-1); c_setIDT_BASE_LIMIT(0x9000,7);
    c_setPE(1); c_setCPL(3); c_setCS(0x1b); c_setSS(0x23); c_setSP(0x800);
    c_setIOPL(test_case==149 ? 0 : 3); c_setIF(1); c_setIP(0x1000); c_setBX(0); c_setEAX(1);
    Ldt=(LDT_ENTRY *)c_GetPhyAdd(0x3000); ZeroMemory(Ldt,8);
    DpmiFaultHandlers[0].cs=0;
    VdmInstallFaultHandler((void *)DpmiFaultHandler);
    c_cpu_simulate(); VdmInstallFaultHandler(NULL);
    ok=c_getBX()==0xbeef && c_getSP()==0x7fa &&
       (*(USHORT *)c_GetPhyAdd(0x7fe)&0x200)!=0;
    wsprintfA(line,"PROTECTED_FAULT_DECLINE_CPU case=%d pass=%d sp=%x saved_flags=%x bx=%x\n",
              test_case,ok,c_getSP(),*(USHORT *)c_GetPhyAdd(0x7fe),c_getBX());
    report(line); return ok;
}

static BOOL v86_unadmitted_fault_probe(ULONG vector, ULONG error) {
    (void)vector; (void)error; ++test_fault; return FALSE;
}
static int v86_explicit_software_int(void) {
    unsigned vector=(test_case==160 || test_case==162 || test_case==164 || test_case==166) ? 3 : 4;
    unsigned char code[]={0xcd,0,0xd6,0xfe};
    BOOL ok; char line[100];
    c_cpu_init(); c_setPE(1); c_setVM(1); c_setCPL(3);
    c_setCS(0x100); c_setSS(0x200); c_setSP(0x800); c_setIP(0x100);
    c_setEFLAGS(c_getEFLAGS() & ~0x800u);
    c_setIOPL(3); code[1]=(unsigned char)vector;
    if(test_case==164 || test_case==165) c_setIOPL(0);
    if(test_case>=162) {
        code[0]=vector==3 ? 0xcc : 0xce; code[1]=0xd6; code[2]=0xfe;
        if(vector==4) c_setEFLAGS(c_getEFLAGS() | 0x800u);
    }
    CopyMemory(c_GetPhyAdd(0x1100),code,sizeof(code));
    if(test_case>=166) {
        unsigned i; ULONG *pte=(ULONG *)c_GetPhyAdd(0x5000);
        ZeroMemory(c_GetPhyAdd(0x4000),0x2000); *(ULONG *)c_GetPhyAdd(0x4000)=0x5007;
        for(i=0;i<512;i++) pte[i]=(i<<12)|7;
        c_setCR3(0x4000); c_setPG(1);
    }
    test_irq=0; test_fault=0; VdmInstallSoftwareIntHandler((void *)swint_origin_probe);
    if(test_case>=164) VdmInstallFaultHandler((void *)v86_unadmitted_fault_probe);
    c_cpu_simulate(); VdmInstallFaultHandler(NULL); VdmInstallSoftwareIntHandler(NULL);
    ok=test_fault==0 && test_irq==vector && c_getCS()==0x100 && c_getSP()==0x800;
    c_setPG(0);
    wsprintfA(line,"V86_EXPLICIT_SWINT case=%d pass=%d vector=%lu\n",test_case,ok,test_irq);
    report(line); return ok;
}

static int v86_a20_word_ram_control(void) {
    extern void c_sas_connect_memory(ULONG,ULONG,int);
    extern void spr_write_word(ULONG,USHORT);
    unsigned char *base=c_GetPhyAdd(0); char line[120];
    c_sas_connect_memory(0xff000,0xfffff,0);
    c_sas_enable_20_bit_wrapping();
    base[0xfffff]=0; base[0]=0x66; base[0x100000]=0x77;
    spr_write_word(0xfffff,0xa55a);
    wsprintfA(line,"A20_ODD_RAM fffff=%02x zero=%02x above=%02x\n",base[0xfffff],base[0],base[0x100000]);
    report(line); c_sas_disable_20_bit_wrapping();
    return base[0xfffff]==0x5a && base[0]==0xa5 && base[0x100000]==0x77;
}
static LONG v86_installed_exception(EXCEPTION_POINTERS *ep) {
    char line[180];
    wsprintfA(line,"V86_REAL_INSTALLED_EXCEPTION code=%lx at=%p access=%lu address=%p\n",
              ep->ExceptionRecord->ExceptionCode,ep->ExceptionRecord->ExceptionAddress,
              ep->ExceptionRecord->NumberParameters ? ep->ExceptionRecord->ExceptionInformation[0] : 0,
              ep->ExceptionRecord->NumberParameters > 1 ? (void *)ep->ExceptionRecord->ExceptionInformation[1] : NULL);
    report(line); return EXCEPTION_EXECUTE_HANDLER;
}
static int vdd_sas_unbound_control(void) {
    extern void c_sas_connect_memory(ULONG,ULONG,int);
    extern unsigned char spr_read_byte(ULONG);
    extern void spr_write_byte(ULONG,unsigned char);
    unsigned char before; char line[90];
    c_sas_connect_memory(0xd0000,0xd0fff,4);
    *c_GetPhyAdd(0xd0000)=0x5a;
    before=spr_read_byte(0xd0000);
    wsprintfA(line,"VDD_SAS_UNBOUND read=%02x\n",before); report(line);
    __try {spr_write_byte(0xd0000,0xa5); report("VDD_SAS_UNBOUND_WRITE_RETURNED\n");}
    __except(v86_installed_exception(GetExceptionInformation())) {return 1;}
    return 0;
}
static BOOL cursor_copy_fault(unsigned long vector, unsigned long error) {
    if(vector!=13 || error!=0)return FALSE;
    ++test_fault;frame_fault_eip=c_getEIP();c_setEIP(0x1010);return TRUE;
}
/* Execute the DIBENG 8-bit cursor-save inner loop through the original CPU.
 * The FS limit ends at the final byte, so an extra iteration cannot pass. */
static int protected_cursor_copy_loop(void) {
    unsigned char gdt[48]={0};
    unsigned char program[]={0xbd,0x30,0x00,0x67,0x26,0x8a,0x0e,
        0x64,0x88,0x0d,0x66,0x46,0x47,0x4d,0x75,0xf3,
        0xb8,0xef,0xbe,0xd6,0xfe};
    BOOL paged=(test_case==175 || test_case==176);
    BOOL overflow=(test_case==174 || test_case==176);
    unsigned i,destination=paged ? 0xff0 : 0x600;
    if(overflow)program[1]=49;
    c_cpu_init();
    *(uint32_t *)(gdt+0x18)=0x0000ffffu;*(uint32_t *)(gdt+0x1c)=0x0000fa0fu;
    *(uint32_t *)(gdt+0x20)=0x0000ffffu;*(uint32_t *)(gdt+0x24)=0x0000f300u;
    *(uint32_t *)(gdt+0x28)=destination+47;*(uint32_t *)(gdt+0x2c)=0x0000f300u;
    CopyMemory(c_GetPhyAdd(paged ? 0x3000 : 0x1000),gdt,sizeof(gdt));
    CopyMemory(c_GetPhyAdd(0xf1000),program,sizeof(program));
    if(paged) {
        uint32_t *pte=(uint32_t *)c_GetPhyAdd(0x5000);
        ZeroMemory(c_GetPhyAdd(0x4000),0x2000);*(uint32_t *)c_GetPhyAdd(0x4000)=0x5007;
        for(i=0;i<512;i++)pte[i]=(i<<12)|7;pte[1]=0x9007;
    }
    for(i=0;i<48;i++){
        unsigned target=paged && i>=16 ? 0x9000+i-16 : destination+i;
        *c_GetPhyAdd(0x500+i)=(unsigned char)(i^0xa5);*c_GetPhyAdd(target)=0;
    }
    *c_GetPhyAdd(paged ? 0x9020 : 0x630)=0x7e;
    c_setGDT_BASE_LIMIT(paged ? 0x3000 : 0x1000,sizeof(gdt)-1);c_setPE(1);c_setCPL(3);
    c_setCS(0x1b);c_setSS(0x23);c_setDS(0x23);c_setES(0x23);c_setFS(0x2b);
    c_setSP(0x800);CCPU_GR[6]=0x500;CCPU_GR[7]=destination;c_setIP(0x1000);
    if(paged){c_setCR3(0x4000);c_setPG(1);}
    test_fault=frame_fault_eip=0;VdmInstallFaultHandler((void *)cursor_copy_fault);
    c_cpu_simulate();VdmInstallFaultHandler(NULL);if(paged)c_setPG(0);
    if((overflow ? (test_fault!=1 || frame_fault_eip!=0x1007 || c_getBP()!=1) :
        (test_fault!=0 || c_getBP()!=0)) || c_getAX()!=0xbeef || CCPU_GR[6]!=0x530 ||
       (CCPU_GR[7]&0xffff)!=destination+48 || *c_GetPhyAdd(paged ? 0x9020 : 0x630)!=0x7e)return 0;
    for(i=0;i<48;i++){
        unsigned target=paged && i>=16 ? 0x9000+i-16 : destination+i;
        if(*c_GetPhyAdd(target)!=(unsigned char)(i^0xa5))return 0;
    }
    return 1;
}

/* Observe actual CCPU -> registered DPMI dispatch, with a bounded escape
 * on failure. The witness never emulates the instruction under test. */
static ULONG dpmi_completed_traps, dpmi_completed_ip, dpmi_declines;
static ULONG dpmi_escape_ip;
static BOOL dpmi_completion_witness(ULONG vector, ULONG error)
{
    extern BOOL DpmiFaultHandler(ULONG, ULONG);
    BOOL handled;
    if (vector == 1) {
        ++dpmi_completed_traps;
        dpmi_completed_ip = c_getEIP();
        c_setEFLAGS(c_getEFLAGS() & ~0x100u);
        return TRUE;
    }
    ++test_fault;
    if (test_fault > 4) {
        ++dpmi_declines;
        c_setEIP(dpmi_escape_ip);
        c_setEFLAGS(c_getEFLAGS() & ~0x100u);
        return TRUE;
    }
    handled = DpmiFaultHandler(vector, error);
    if (!handled) {
        ++dpmi_declines;
        c_setEIP(dpmi_escape_ip);
        c_setEFLAGS(c_getEFLAGS() & ~0x100u);
    }
    return TRUE;
}
static int dpmi_completed_instruction(void)
{
    UCHAR ldt[40] = {0};
    const UCHAR cli_sti[] = {0xfa,0xfb,0xb8,0xef,0xbe,0xd6,0xfe};
    const UCHAR cr0[] = {0x0f,0x20,0xc0,0xbb,0xef,0xbe,0xd6,0xfe};
    const ULONG flags = 0xed7u; /* OF/DF/IF/SF/ZF/AF/PF/CF, IOPL0. */
    ULONG actual;
    BOOL ok;
    char line[220];
    c_cpu_init();
    *(ULONG *)(ldt+0x18)=0x0000ffffu;
    *(ULONG *)(ldt+0x1c)=0x0000fa0fu;
    *(ULONG *)(ldt+0x20)=0x0000ffffu;
    *(ULONG *)(ldt+0x24)=0x0000f300u;
    CopyMemory(c_GetPhyAdd(TestDosxLdt),ldt,sizeof(ldt));
    CopyMemory(c_GetPhyAdd(0xf1000),test_case==177 ? cli_sti : cr0,
               test_case==177 ? sizeof(cli_sti) : sizeof(cr0));
    c_setLDT_SELECTOR(0x28); c_setLDT_BASE_LIMIT(TestDosxLdt,sizeof(ldt)-1);
    c_setPE(1); c_setCPL(3); c_setCS(0x1f); c_setSS(0x27);
    c_setSP(0x800); c_setIOPL(0); c_setEIP(0x1000); c_setBX(0); c_setEAX(0);
    IntelBase=(ULONG)(ULONG_PTR)c_GetPhyAdd(0);
    Ldt=(LDT_ENTRY *)c_GetPhyAdd(TestDosxLdt); bind_test_dosx_context();
    ZeroMemory(DpmiFaultHandlers,sizeof(FAULT_HANDLER)*32);
    *(ULONG *)c_GetPhyAdd(FIXED_NTVDMSTATE_LINEAR)=VIRTUAL_INTERRUPT_BIT;
    c_setIOPL(test_case==180 ? 3 : 0);
    c_setEFLAGS(flags | (test_case==179 ? 0x100u : 0));
    c_setIF(1); /* c_setEFLAGS deliberately obeys CPL/IOPL for IF. */
    test_fault=dpmi_completed_traps=dpmi_completed_ip=dpmi_declines=0;
    dpmi_escape_ip=test_case==177 ? 0x1005 : 0x1006;
    VdmInstallFaultHandler((void *)dpmi_completion_witness);
    c_cpu_simulate(); VdmInstallFaultHandler(NULL);
    actual=c_getEFLAGS();
    ok=!dpmi_declines && (actual & flags)==flags;
    if(test_case==177) ok=ok && test_fault==2 && c_getAX()==0xbeef &&
        (*(ULONG *)c_GetPhyAdd(FIXED_NTVDMSTATE_LINEAR)&VIRTUAL_INTERRUPT_BIT);
    else ok=ok && test_fault==1 && c_getBX()==0xbeef;
    if(test_case==179) ok=ok && dpmi_completed_traps==1 && dpmi_completed_ip==0x1003;
    wsprintfA(line,"DPMI_COMPLETION case=%d pass=%d faults=%lu declined=%lu flags=%08lx traps=%lu trap_ip=%08lx\n",
        test_case,ok,test_fault,dpmi_declines,actual,dpmi_completed_traps,dpmi_completed_ip);
    report(line); return ok;
}

static unsigned scalar_calls, scalar_width, scalar_bad;
static ULONG scalar_value;
static void scalar_inb(io_addr port, half_word *value)
{
    if(port!=0x80) ++scalar_bad;
    if (test_case == 191) {
        /* A nested FE return runs with TF clear. The outer IN still owes
         * its single-step trap at the instruction following the port read. */
        ULONG ip = c_getEIP(), flags = c_getEFLAGS();
        c_GetPhyAdd(0xf2000)[0] = 0xd6;
        c_GetPhyAdd(0xf2000)[1] = 0xfe;
        c_setEFLAGS(flags & ~0x100u);
        c_setEIP(0x2000);
        c_cpu_simulate();
        c_setEIP(ip);
        c_setEFLAGS(flags);
    }
    ++scalar_calls; scalar_width=1; *value=0xa5;
}
static void scalar_inw(io_addr port, word *value)
{
    if(port!=0x80+2*scalar_calls) ++scalar_bad;
    ++scalar_calls; scalar_width=2; *value=port==0x80 ? 0xa55a : 0xc33c;
}
static void scalar_outb(io_addr port, half_word value)
{
    if(port!=0x80) ++scalar_bad;
    ++scalar_calls; scalar_width=1; scalar_value=value;
}
static void scalar_outw(io_addr port, word value)
{
    if(port!=0x80+2*scalar_calls) ++scalar_bad;
    scalar_value|=(ULONG)value<<(16*scalar_calls);
    ++scalar_calls; scalar_width=2;
}
static void dpmi_scalar_setup(BOOL big, ULONG limit)
{
    UCHAR ldt[40]={0};
    half_word adapter=IO_MAX_NUMBER_ADAPTORS-1;
    c_cpu_init(); io_init();
    io_define_inb(adapter,scalar_inb); io_define_outb(adapter,scalar_outb);
    Ios_inw_function[adapter]=scalar_inw; Ios_outw_function[adapter]=scalar_outw;
    io_connect_port(0x80,adapter,IO_READ_WRITE);
    io_connect_port(0x82,adapter,IO_READ_WRITE);
    *(ULONG *)(ldt+0x18)=limit;
    *(ULONG *)(ldt+0x1c)=0x0000fa0fu|(big ? 0x00400000u : 0);
    *(ULONG *)(ldt+0x20)=0xffff;
    *(ULONG *)(ldt+0x24)=0x0000f300u;
    CopyMemory(c_GetPhyAdd(TestDosxLdt),ldt,sizeof(ldt));
    c_setLDT_SELECTOR(0x28); c_setLDT_BASE_LIMIT(TestDosxLdt,sizeof(ldt)-1);
    c_setPE(1); c_setCPL(3); c_setCS(0x1f); c_setSS(0x27);
    c_setSP(0x800); c_setIOPL(0); c_setEIP(0x1000); c_setEAX(0x12345678);
    CCPU_GR[2]=0x80;
    IntelBase=(ULONG)(ULONG_PTR)c_GetPhyAdd(0);
    Ldt=(LDT_ENTRY *)c_GetPhyAdd(TestDosxLdt); bind_test_dosx_context();
    ZeroMemory(DpmiFaultHandlers,sizeof(FAULT_HANDLER)*32);
    c_setEFLAGS(0xed7); c_setIF(1);
    scalar_calls=scalar_width=scalar_bad=scalar_value=0;
    test_fault=dpmi_declines=dpmi_completed_traps=dpmi_completed_ip=0;
}
/* Execute every scalar encoding through the real permission fault and DPMI
 * callback. The endpoint records width, port and value independently. */
static int dpmi_scalar_matrix(void)
{
    const UCHAR opcodes[]={0xe4,0xe5,0xe6,0xe7,0xec,0xed,0xee,0xef};
    unsigned big,prefix,k,total=0;
    for(big=0;big<2;++big) for(prefix=0;prefix<4;++prefix) for(k=0;k<8;++k) {
        UCHAR code[20]; unsigned n=0,width,expected_calls;
        ULONG mask,expected; BOOL ok; char line[220];
        dpmi_scalar_setup(big,0xffff);
        /* Match the CPU instruction backing, including the VGA aperture. */
        if(test_case==189 || test_case==190) {
            Ldt[3].HighWord.Bytes.BaseMid=test_case==189 ? 0x0a : 0x0b;
            c_setCS(0x1f);
        }
        if(prefix) code[n++]=0x66;
        if(prefix==2) {code[n++]=0x66;code[n++]=0x67;code[n++]=0x2e;}
        if(prefix==3) {
            static const UCHAR extra[]={0x26,0x36,0x3e,0x64,0x65,0xf2,0xf3,0x2e};
            code[n++]=extra[k];
        }
        /* An immediate port must win over DX. DX opcodes ignore the high word. */
        CCPU_GR[2]=k<4 ? 0x82 : 0x10080;
        code[n++]=opcodes[k]; if(k<4) code[n++]=0x80;
        dpmi_escape_ip=0x1000+n;
        code[n++]=0xd6;code[n++]=0xfe;
        CopyMemory(c_GetPhyAdd(test_case==189 ? 0xa1000 :
            test_case==190 ? 0xb1000 : 0xf1000),code,n);
        c_setEFLAGS(c_getEFLAGS()|0x100);
        VdmInstallFaultHandler((void *)dpmi_completion_witness);
        c_cpu_simulate(); VdmInstallFaultHandler(NULL);
        width=(k&1) ? ((big != (prefix!=0)) ? 4 : 2) : 1;
        expected_calls=width==4 ? 2 : 1;
        mask=width==4 ? 0xffffffffu : width==2 ? 0xffff : 0xff;
        expected=(k&2) ? (0x12345678&mask) :
            (width==4 ? 0xc33ca55a : width==2 ? 0x1234a55a : 0x123456a5);
        ok=!dpmi_declines && test_fault==1 && !scalar_bad && CCPU_GR[2]==(k<4 ? 0x82 : 0x10080) &&
            scalar_calls==expected_calls && scalar_width==(width==1 ? 1 : 2) &&
            ((k&2) ? scalar_value : c_getEAX())==expected &&
            (c_getEFLAGS()&0xed7)==0xed7 && dpmi_completed_traps==1 &&
            dpmi_completed_ip==dpmi_escape_ip;
        wsprintfA(line,"DPMI_SCALAR big=%u prefix=%u opcode=%02x pass=%d width=%u calls=%u faults=%lu decline=%lu flags=%lx trap=%lx\n",
            big,prefix,opcodes[k],ok,width,scalar_calls,test_fault,dpmi_declines,c_getEFLAGS(),dpmi_completed_ip);
        report(line); if(!ok)return 0; ++total;
    }
    return total==64;
}

static int dpmi_decode_boundaries(void)
{
    extern BOOL DpmiEmulateInstruction(void);
    const UCHAR unsupported[][3]={{0xf0,0xe6,0x80},{0x6c,0,0},{0x6e,0,0},
        {0x0f,0x06,0},{0x0f,0x01,0xf0},{0x0f,0x21,0xc0},{0x0f,0x23,0xc0},
        {0x0f,0x0b,0},{0x0f,0x20,0}};
    UCHAR code[17]; unsigned k,i; BOOL handled,ok;
    ULONG before,offset; char line[160];
    {
        extern USHORT DosxRmCodeSelector;
        const UCHAR prefixed[]={0x66,0x8e,0xe8};
        for(k=0;k<2;k++) {
            dpmi_scalar_setup(FALSE,0x1001+k);
            DosxRmCodeSelector=0x1f;
            CopyMemory(c_GetPhyAdd(0xf1000),prefixed,sizeof(prefixed));
            handled=DpmiEmulateInstruction();
            if(handled!=(BOOL)k || c_getEIP()!=(k ? 0x1003 : 0x1000))return 0;
        }
        report("PASS prefixed GS operand at and beyond CS limit\n");
    }
    /* Neither LOCK nor an unsupported 0F opcode may fetch the next page. */
    for(k=0;k<2;++k) {
        ULONG *pte;
        dpmi_scalar_setup(FALSE,0xffff);
        pte=(ULONG *)c_GetPhyAdd(0x5000);
        ZeroMemory(c_GetPhyAdd(0x4000),0x2000);
        *(ULONG *)c_GetPhyAdd(0x4000)=0x5007;
        for(i=0;i<512;++i)pte[i]=(i<<12)|7;
        offset=k ? 0xffe : 0xfff;
        *c_GetPhyAdd(0xf0ffe)=0x0f;
        *c_GetPhyAdd(0xf0fff)=k ? 0x06 : 0xf0;
        *c_GetPhyAdd(0xf1000)=0xee;
        c_setEIP(offset);before=c_getEFLAGS();
        c_setCR3(0x4000);c_setPG(1);
        handled=DpmiEmulateInstruction();
        c_setPG(0);
        wsprintfA(line,"stop=%u pte0=%lx pte1=%lx ip=%lx\n",k,pte[0xf0],pte[0xf1],c_getEIP());report(line);
        if(handled || scalar_calls || c_getEIP()!=offset || c_getEFLAGS()!=before ||
            !(pte[0xf0]&0x20) || (pte[0xf1]&0x20))return 0;
    }
    for(k=0;k<16;++k) {
        dpmi_scalar_setup(FALSE,k==9 ? 0x1000 : 0xffff);
        ZeroMemory(code,sizeof(code));offset=0x1000;
        if(k<9)CopyMemory(code,unsupported[k],3);
        else if(k==9){code[0]=0xe6;code[1]=0x80;}
        else if(k==10 || k==11) {
            memset(code,0x66,k==10 ? 14 : 15);code[k==10 ? 14 : 15]=0xee;
        } else {
            ULONG *pte=(ULONG *)c_GetPhyAdd(0x5000);
            offset=0xfff; code[0]=0xe6; code[1]=0x80;
            ZeroMemory(c_GetPhyAdd(0x4000),0x2000);*(ULONG *)c_GetPhyAdd(0x4000)=0x5007;
            for(i=0;i<512;++i)pte[i]=(i<<12)|7;
            pte[0xf1]=k==12 ? 0 : k==13 ? 0x6003 : 0x6007;
            /* Selected 386 combines PDE/PTE U/S with OR, unlike 486. */
            if(k==13)*(ULONG *)c_GetPhyAdd(0x4000)=0x5003;
            *c_GetPhyAdd(0x6000)=0x80;
            *c_GetPhyAdd(0xf1000)=0x81; /* A contiguous-alias fallback is wrong. */
            if(k==15) {pte[0xf0]=0; offset=0xfff;}
            c_setCR3(0x4000);c_setPG(1);
        }
        if(k>=12)*c_GetPhyAdd(0xf0fff)=code[0];
        else CopyMemory(c_GetPhyAdd(0xf1000),code,sizeof(code));
        c_setEIP(offset); before=c_getEFLAGS();
        handled=DpmiFaultHandler(13,0);
        if(k>=12)c_setPG(0);
        ok=handled==(k==10 || k==14) && !scalar_bad &&
            scalar_calls==(handled ? 1u : 0u) && c_getEFLAGS()==before &&
            c_getEIP()==offset+(handled ? (k==10 ? 15 : 2) : 0);
        wsprintfA(line,"DPMI_DECODE_BOUNDARY case=%u pass=%d handled=%d calls=%u ip=%lx\n",
            k,ok,handled,scalar_calls,c_getEIP());report(line);if(!ok)return 0;
    }
    return 1;
}
static int dpmi_ownership_rejection(void)
{
    extern USHORT LdtMaxSel;
    extern BOOL DpmiHwIntHandler(ULONG);
    extern void *Idt;
    extern ULONG c_getESP(void);
    unsigned state,entry;
    for(state=0;state<5;++state) for(entry=0;entry<3;++entry) {
        ULONG flags,ip,sp; USHORT cs,ss; BOOL handled;
        dpmi_scalar_setup(FALSE,0xffff);
        *c_GetPhyAdd(0xf1000)=0xec;
        LockedPMStackCount=0;
        /* Before DOSX publishes the tables the CPU has no bound LDTR. */
        if(state==0){Ldt=NULL;c_setLDT_SELECTOR(0);c_setLDT_BASE_LIMIT(0,0);}
        if(state==1)Idt=NULL;
        if(state==2)c_setGDT_BASE_LIMIT(0x2008,0xff);
        if(state==3)c_setLDT_BASE_LIMIT(0x3000,39);
        if(state==4)c_setVM(1);
        flags=c_getEFLAGS();ip=c_getEIP();sp=c_getESP();cs=c_getCS();ss=c_getSS();
        handled=entry==0 ? DpmiHwIntHandler(8) : entry==1 ?
            DpmiSwIntHandler(0x21) : DpmiFaultHandler(13,0);
        if(handled || scalar_calls || c_getEFLAGS()!=flags || c_getEIP()!=ip ||
           c_getESP()!=sp || c_getCS()!=cs || c_getSS()!=ss || LockedPMStackCount)return 0;
    }
    /* Owned contexts also decline missing handlers / failed frames without flags leakage. */
    for(entry=0;entry<3;++entry) {
        ULONG flags,ip,sp; BOOL handled;
        dpmi_scalar_setup(FALSE,0xffff);
        LockedPMStackSel=0x27;LockedPMStackCount=entry==2 ? 1 : 0;
        LdtMaxSel=0x28;
        Ldt[4].LimitLow=0;
        c_setEFLAGS(c_getEFLAGS()|0x4300);
        DpmiFaultHandlers[0].cs=entry==1 ? 0 : 0x1f;
        flags=c_getEFLAGS();ip=c_getEIP();sp=c_getESP();
        handled=entry==0 ? DpmiHwIntHandler(8) : DpmiFaultHandler(0,0);
        if(handled || c_getEFLAGS()!=flags || c_getEIP()!=ip || c_getESP()!=sp ||
           c_getSS()!=0x27 || LockedPMStackCount!=(entry==2 ? 1u : 0u))return 0;
    }
    for(entry=0;entry<2;++entry) {
        extern void (*DpmiMajorFunctionTable[])(void);
        ULONG *state, before;
        dpmi_scalar_setup(FALSE,0xffff);
        state=(ULONG *)c_GetPhyAdd(FIXED_NTVDMSTATE_LINEAR);
        *state=0x801 | (entry ? 0 : VIRTUAL_INTERRUPT_BIT);
        c_setIF(!entry);
        before=c_getEFLAGS();
        *c_GetPhyAdd(0xf1000)=entry ? 0xfb : 0xfa;
        if(!DpmiFaultHandler(13,0) || c_getEIP()!=0x1001 ||
            c_getEFLAGS()!=(before^0x200))return 0;
        c_setEAX(0x0902);
        DpmiMajorFunctionTable[9]();
        if(c_getAL()!=entry ||
            *state!=(0x801 | (entry ? VIRTUAL_INTERRUPT_BIT : 0)))return 0;
    }
    report("PASS CLI/STI virtual and CPU IF transitions\n");
    {
        extern void DpmiGetFastBopEntry(void);
        extern USHORT c_getDX(void), c_getES(void);
        dpmi_scalar_setup(FALSE,0xffff);
        c_setBX(0x1234); c_setES(0x27);
        DpmiGetFastBopEntry();
        if(c_getBX() || c_getDX() || c_getES())return 0;
        report("PASS CCPU declines native fast BOP\n");
    }
    /* ModR/M C3 selects EBX for both directions of a CR0 move. */
    for(entry=0;entry<2;++entry) {
        extern ULONG c_getEBX(void), c_getECX(void);
        extern void c_setECX(ULONG);
        UCHAR code[]={0x0f,entry ? 0x22 : 0x20,0xc3};
        ULONG cr;
        dpmi_scalar_setup(FALSE,0xffff);
        cr=c_getCR0();
        c_setECX(cr^8u); c_setEBX(cr^4u);
        CopyMemory(c_GetPhyAdd(0xf1000),code,sizeof(code));
        if(!DpmiFaultHandler(13,0) || c_getEIP()!=0x1003 ||
           c_getECX()!=(cr^8u) || c_getEBX()!=(entry ? cr^4u : cr) ||
           c_getCR0()!=(entry ? cr^4u : cr))return 0;
    }
    report("PASS CR0 moves select EBX and preserve ECX\n");
    report("PASS DPMI three-entry ownership rejection and frame rollback\n");
    return 1;
}
static ULONG dpmi_irq_ip,dpmi_irq_bx,dpmi_irq_state;
static BOOL dpmi_pending_irq(ULONG vector)
{
    ++test_irq;dpmi_irq_ip=c_getEIP();dpmi_irq_bx=c_getBX();
    dpmi_irq_state=*(ULONG *)c_GetPhyAdd(FIXED_NTVDMSTATE_LINEAR);
    if(vector!=8)++scalar_bad;
    ica_outb(0x20,0x20);return TRUE;
}
static int dpmi_irq_boundary(void)
{
    const UCHAR code[]={0xfa,0x90,0xfb,0xbb,0x11,0x11,0x90,0xd6,0xfe};
    UCHAR isr,irr; BOOL ok;char line[180];
    dpmi_scalar_setup(FALSE,0xffff);c_setBX(0);
    CopyMemory(c_GetPhyAdd(0xf1000),code,sizeof(code));dpmi_escape_ip=0x1007;
    *(ULONG *)c_GetPhyAdd(FIXED_NTVDMSTATE_LINEAR)=VIRTUAL_INTERRUPT_BIT;
    InitializeIcaLock();ica0_init();ica1_init();DelayIrqLine=0;
    ica_outb(0x20,0x11);ica_outb(0x21,8);ica_outb(0x21,4);
    ica_outb(0x21,1);ica_outb(0x21,0xfe);
    test_irq=dpmi_irq_ip=dpmi_irq_bx=0;
    VdmInstallFaultHandler((void *)dpmi_completion_witness);
    VdmInstallHardwareIntHandler((void *)dpmi_pending_irq);
    ica_hw_interrupt(0,0,1);c_cpu_simulate();
    VdmInstallHardwareIntHandler(NULL);VdmInstallFaultHandler(NULL);
    ica_outb(0x20,0x0b);ica_inb(0x20,&isr);ica_outb(0x20,0x0a);ica_inb(0x20,&irr);
    ok=!dpmi_declines && !scalar_bad && test_fault==2 && test_irq==1 &&
        dpmi_irq_ip==0x1006 && dpmi_irq_bx==0x1111 &&
        (dpmi_irq_state&VIRTUAL_INTERRUPT_BIT) && !(isr&1) && !(irr&1);
    wsprintfA(line,"DPMI_IRQ_BOUNDARY pass=%d faults=%lu irq=%lu ip=%lx bx=%lx state=%lx isr=%x irr=%x\n",
        ok,test_fault,test_irq,dpmi_irq_ip,dpmi_irq_bx,dpmi_irq_state,isr,irr);
    report(line);return ok;
}

#include "compat/worker/monitor_context_interface.h"
#ifndef _X86_
#define _X86_
#endif
#include <vdm.h>
extern struct _Vdm_Tib VdmTib;
extern BOOL ntvdm_exe_dpmi_initialize(void);

/* RMCallBackCall enters the client at CPL 3. Capture actual flags in ES
 * before BOP FE returns control to the real-mode frame restorer. */
static int dpmi_callback_flags(void)
{
    extern void DpmiSwitchToRealMode(void), DpmiRMCallBackCall(void);
    extern USHORT DosxRmCodeSegment, DosxStackSegment, DosxRmCodeSelector;
    extern USHORT RMCallBackBopSeg, LdtMaxSel;
    extern RMCB_INFO DpmiRmcb[];
    /* pushf / pop ax / mov es:[1300h],ax / BOP FE */
    static const BYTE code[]={0x9c,0x58,0x26,0xa3,0,0x13,0xd6,0xfe};
    unsigned app, level;
    for(app=0;app<2;++app) for(level=0;level<4;++level) {
        USHORT *saved, flags;
        dpmi_scalar_setup(FALSE,0xffff);
        LdtMaxSel=0x28; LockedPMStackSel=0x27; LockedPMStackCount=0;
        CurrentAppFlags=(USHORT)app;
        DosxRmCodeSegment=RMCallBackBopSeg=0x1600;
        DosxStackSegment=0; DosxRmCodeSelector=0x1f;
        DpmiRmcb[0].bInUse=TRUE;
        DpmiRmcb[0].StackSel=DpmiRmcb[0].StrucSeg=0x27;
        DpmiRmcb[0].StrucOffset=0x1200;
        DpmiRmcb[0].ProcSeg=0x1f; DpmiRmcb[0].ProcOffset=0x1500;
        CopyMemory(c_GetPhyAdd(0xf1500),code,sizeof(code));
        saved=(USHORT *)c_GetPhyAdd(0x1300);
        *saved=0;
        DpmiSwitchToRealMode();
        c_setSS(0); c_setESP(0x800); c_setIP(0x104); c_setIOPL(level);
        flags=(USHORT)c_getEFLAGS();
        DpmiRMCallBackCall();
        if((flags&0x3000)!=(level<<12) || *saved!=flags ||
            (USHORT)c_getEFLAGS()!=flags || LockedPMStackCount || (c_getCR0()&1))return 0;
    }
    report("PASS DPMI callback PUSHF across both frame widths and four IOPLs\n");
    return 1;
}

/* Exercise the shared original calculator, independent frame/stack widths,
 * original ABI wrapper, and rejected frames without CPU state mutation. */
static int dpmi_shared_stack_frame(void)
{
    extern ULONG c_getESP(void);
    extern USHORT LdtMaxSel;
    extern BOOL BuildStackFrame(ULONG, PUCHAR *, PULONG);
    extern BOOL BuildStackFrameWithWidth(ULONG, BOOL, PUCHAR *, PULONG);
    unsigned big, wide, app;
    PUCHAR pointer;
    ULONG next;
    for (big=0; big<2; ++big) for (wide=0; wide<2; ++wide)
        for (app=0; app<2; ++app) {
            dpmi_scalar_setup(FALSE, 0xffff);
            Ldt[4].HighWord.Bits.Default_Big=big;
            c_setSS(0x27); c_setESP(0x800); CurrentAppFlags=(USHORT)app;
            if (!BuildStackFrameWithWidth(3, wide, &pointer, &next) ||
                next != 0x800-3*(wide ? 4 : 2) ||
                pointer != c_GetPhyAdd(0x800) || c_getESP()!=0x800 ||
                CurrentAppFlags!=app) return 0;
            if (!BuildStackFrame(3, &pointer, &next) ||
                next != 0x800-3*(app ? 4 : 2)) return 0;
        }
    /* A 16-bit stack updates SP, preserving the upper half of ESP even
     * when the installed interrupt handler consumes a 32-bit frame. */
    for (big=0; big<2; ++big) for (wide=0; wide<2; ++wide) {
        ULONG initial = big ? 0x800 : 0x12340800;
        ULONG expected = initial - 3*(wide ? 4 : 2);
        char line[160];
        dpmi_scalar_setup(FALSE, 0xffff);
        LdtMaxSel=0x28;
        Ldt[4].HighWord.Bits.Default_Big=big;
        c_setSS(0x27); c_setESP(initial); CurrentAppFlags=0;
        DpmiInterruptHandlers[0x31].cs=0x1f;
        DpmiInterruptHandlers[0x31].flags=wide ? VDM_INT_32 : 0;
        DpmiInterruptHandlers[0x31].eip=0x1200;
        /* The same installed handler must decline V86 without touching the frame. */
        c_setVM(1);
        if (DpmiSwIntHandler(0x31) || c_getESP()!=initial) return 0;
        c_setVM(0);
        if (!DpmiSwIntHandler(0x31) || c_getESP()!=expected) {
            wsprintfA(line,"FAIL DPMI stack=%u handler=%u ESP=%lx expected=%lx\n",
                big,wide,c_getESP(),expected);
            report(line);
            return 0;
        }
    }
    pointer=(PUCHAR)1; next=0x1234;
    c_setESP(4);
    if (BuildStackFrameWithWidth(3, TRUE, &pointer, &next) ||
        c_getESP()!=4) return 0;
    Ldt[4].BaseLow=0; Ldt[4].HighWord.Bytes.BaseMid=0x30;
    c_setSS(0x27); c_setESP(0x800);
    if (BuildStackFrameWithWidth(3, TRUE, &pointer, &next) ||
        c_getESP()!=0x800) return 0;
    {
        /* A six-byte frame can borrow across bit 16 on a 32-bit stack. */
        ULONG flags;
        dpmi_scalar_setup(FALSE,0xffff);
        LdtMaxSel=0x28;
        Ldt[4].HighWord.Bits.Default_Big=1;
        Ldt[4].HighWord.Bits.LimitHi=1;
        c_setSS(0x27); c_setESP(0x10004);
        DpmiInterruptHandlers[0x31].cs=0x1f;
        DpmiInterruptHandlers[0x31].flags=0;
        DpmiInterruptHandlers[0x31].eip=0x1200;
        c_setEFLAGS(c_getEFLAGS()|0x4100);
        flags=c_getEFLAGS();
        if((flags&0x4100)!=0x4100 || !DpmiSwIntHandler(0x31) ||
            c_getESP()!=0xfffe || (c_getEFLAGS()&0x4100) ||
            *(USHORT *)c_GetPhyAdd(0x10002)!=(USHORT)(flags&~0x4000u)) {
            report("FAIL narrow handler crossing 64K on wide stack\n");
            return 0;
        }
        /* A rejected dispatch must leave NT and TF intact for the caller. */
        c_setESP(4); c_setEFLAGS(c_getEFLAGS()|0x4100);
        flags=c_getEFLAGS();
        if((flags&0x4100)!=0x4100 || DpmiSwIntHandler(0x31) ||
            c_getEFLAGS()!=flags || c_getESP()!=4) {
            report("FAIL rejected frame changed flags or stack\n");
            return 0;
        }
        report("PASS DPMI stack crossing and rejected NT/TF preservation\n");
    }
    report("PASS shared DPMI frame widths, original wrapper and rejection contract\n");
    return 1;
}

/* Pair the actual software-INT producer with DOSX's INT31 host return.
 * Client width, handler width and stack address width are independent. */
static int dpmi_int31_return_frame(void)
{
    extern VOID DpmiInitRegisterSize(void), DpmiInt31Entry(void);
    extern USHORT LdtMaxSel;
    extern ULONG c_getESP(void);
    extern USHORT c_getDS(void);
    unsigned big, wide, app, failed=0;
    for (big=0; big<2; ++big) for (wide=0; wide<2; ++wide)
        for (app=0; app<2; ++app) {
            ULONG flags, sp; BOOL ok; char line[200];
            dpmi_scalar_setup(FALSE, 0xffff);
            LdtMaxSel=0x28;
            Ldt[4].HighWord.Bits.Default_Big=big;
            c_setSS(0x27); c_setDS(0x27); c_setESP(0x800);
            CurrentAppFlags=(USHORT)app;
            DpmiInitRegisterSize();
            DpmiInterruptHandlers[0x31].cs=0x1f;
            DpmiInterruptHandlers[0x31].flags=wide ? VDM_INT_32 : 0;
            DpmiInterruptHandlers[0x31].eip=0x1200;
            c_setEIP(0x145); c_setEAX(0xff00);
            flags=c_getEFLAGS();
            if (!DpmiSwIntHandler(0x31)) {
                report("FAIL DPMI_INT31_RETURN software interrupt was not dispatched\n");
                return 0;
            }
            /* Check the producer independently of the paired return decoder. */
            sp=c_getESP();
            if(sp!=0x800-(wide ? 12 : 6))return 0;
            if(wide) {
                const ULONG *frame=(const ULONG *)c_GetPhyAdd(sp);
                if(frame[0]!=0x145 || frame[1]!=0x1f || frame[2]!=(flags&~0x4000u))return 0;
            } else {
                const USHORT *frame=(const USHORT *)c_GetPhyAdd(sp);
                if(frame[0]!=0x145 || frame[1]!=0x1f || frame[2]!=(USHORT)(flags&~0x4000u))return 0;
            }
            sp-=sizeof(USHORT);
            *(USHORT *)c_GetPhyAdd(sp)=0x27; /* PMIntr31 pushes DS. */
            c_setESP(sp);
            DpmiInt31Entry();
            ok=c_getCS()==0x1f && c_getEIP()==0x145 &&
                c_getESP()==0x800 && c_getDS()==0x27 &&
                (c_getEFLAGS()&0xed7)==((flags|1)&0xed7) &&
                CurrentAppFlags==app;
            wsprintfA(line,"DPMI_INT31_RETURN app=%u handler=%u stack=%u pass=%d cs=%x ip=%lx sp=%lx flags=%lx\n",
                app,wide,big,ok,c_getCS(),c_getEIP(),c_getESP(),c_getEFLAGS());
            report(line); if (!ok) ++failed;
            if(!ok)continue;
            {
                extern void c_setECX(ULONG), c_setEDX(ULONG);
                unsigned i;
                /* PMIntr31 returns the allocated slot in BX, not the address high word. */
                for(i=0;i<9;++i) {
                    c_setEAX(i<5 ? 0x0b00 : 0x0b01);
                    c_setBX(i<5 ? 0x12 : (USHORT)(i-5));
                    c_setECX(0x100+i); c_setEDX(0x101);
                    if(!DpmiSwIntHandler(0x31))return 0;
                    sp=c_getESP()-sizeof(USHORT);
                    *(USHORT *)c_GetPhyAdd(sp)=0x27;
                    c_setESP(sp);
                    DpmiInt31Entry();
                    if(!!c_getCF()!=(i==4) || c_getESP()!=0x800 ||
                       (i<4 && c_getBX()!=i) || (i==4 && c_getBX()!=0x12))return 0;
                }
            }
        }
    {
        extern void DpmiUnhandledExceptionHandler(void);
        ULONG *fault, *ret;
        dpmi_scalar_setup(TRUE,0xffff);
        CurrentAppFlags=1;
        DpmiInitRegisterSize();
        c_setESP(0x800);
        *c_GetPhyAdd(0xf1000)=3;
        DpmiInterruptHandlers[3].cs=0x1f;
        DpmiInterruptHandlers[3].eip=0x456;
        fault=(ULONG *)c_GetPhyAdd(0x800);
        fault[0]=0x654; fault[1]=0x1f;
        fault[3]=0x314; fault[4]=0x1f; fault[5]=0x346;
        fault[6]=0x700; fault[7]=0x27;
        ret=(ULONG *)c_GetPhyAdd(0x6f4);
        ret[-1]=ret[0]=ret[1]=ret[2]=ret[3]=0xcccccccc;
        DpmiUnhandledExceptionHandler();
        if(ret[-1]!=0xcccccccc || ret[3]!=0xcccccccc ||
            ret[0]!=0x314 || ret[1]!=0x1f || ret[2]!=0x346 ||
            fault[3]!=0x456 || fault[4]!=0x1f || fault[5]!=0x46 ||
            fault[6]!=0x6f4 || c_getEIP()!=0x654 || c_getESP()!=0x808)return 0;
    }
    {
        extern void DpmiUnhandledExceptionHandler(void);
        int big;
        for(big=0;big<=1;++big){
            USHORT *fault,*ret;
            dpmi_scalar_setup(big,0xffff);
            CurrentAppFlags=0;
            DpmiInitRegisterSize();
            c_setESP(0x800);
            *c_GetPhyAdd(0xf1000)=3;
            DpmiInterruptHandlers[3].cs=0x1f;
            DpmiInterruptHandlers[3].eip=0x456;
            fault=(USHORT *)c_GetPhyAdd(0x800);
            fault[-2]=fault[-1]=0xcccc;
            fault[0]=0x654; fault[1]=0x1f; fault[2]=0xaaaa;
            fault[3]=0x314; fault[4]=0x1f; fault[5]=0x346;
            fault[6]=0x700; fault[7]=0x27;
            ret=(USHORT *)c_GetPhyAdd(0x6fa);
            ret[-1]=ret[0]=ret[1]=ret[2]=ret[3]=0xcccc;
            DpmiUnhandledExceptionHandler();
            if(big){
                if(fault[-2]!=0xcccc || fault[-1]!=0x654 || fault[0]!=0x1f ||
                    fault[1]!=0x146 || fault[2]!=0xaaaa || c_getEIP()!=0x456 ||
                    c_getESP()!=0x7fe || ret[0]!=0xcccc || fault[6]!=0x700)return 0;
            }else if(ret[-1]!=0xcccc || ret[3]!=0xcccc ||
                ret[0]!=0x314 || ret[1]!=0x1f || ret[2]!=0x346 ||
                fault[3]!=0x456 || fault[4]!=0x1f || fault[5]!=0x46 ||
                fault[6]!=0x6fa || c_getEIP()!=0x654 || c_getESP()!=0x804)return 0;
        }
        report("PASS INT31 unhandled fault transfer widths\n");
    }
    {
        extern ULONG Cpu40GdtShadowAddress, c_getGDT_BASE(void), c_getLDT_BASE(void);
        extern void *Idt;
        int mode;
        for(mode=0;mode<6;++mode){
            ULONG flags;
            dpmi_scalar_setup(FALSE,0xffff);
            *c_GetPhyAdd(0xf1000)=0xfa; /* CLI advances EIP only for the DOSX owner. */
            c_setIF(1);
            switch(mode){
            case 0: Idt=NULL; break;
            case 1: c_setGDT_BASE_LIMIT(c_getGDT_BASE()+0x1000,0xff); break;
            case 2: c_setLDT_BASE_LIMIT(c_getLDT_BASE()+0x1000,39); break;
            case 3: c_setVM(1); break;
            case 4:
                Cpu40GdtShadowAddress=0;
                c_setGDT_BASE_LIMIT(0,0xff);
                c_setLDT_BASE_LIMIT(TestDosxTableBytes,39);
                break;
            }
            flags=c_getEFLAGS();
            if(((flags&0x20000)!=0)!=(mode==3))return 0;
            if(DpmiFaultHandler(13,0)!=(mode==5) ||
                c_getEIP()!=(mode==5 ? 0x1001 : 0x1000) ||
                c_getEFLAGS()!=(mode==5 ? flags&~0x200u : flags))return 0;
        }
        report("PASS DOSX fault ownership\n");
    }
    report("PASS INT31 debug handles and exhaustion\n");
    return failed==0;
}

static int real_reload;
static void dos_reload_segments(void)
{
    extern void DpmiSwitchToRealMode(void), DpmiSwitchToProtectedMode(void);
    extern ULONG c_getDS_BASE(void), c_getES_BASE(void);
    DpmiSwitchToRealMode();
    /* NTDOS msdisp.asm pops both selectors before returning. */
    c_setDS(0x47);
    c_setES(0x47);
    real_reload = c_getDS_BASE()==0x470 && c_getES_BASE()==0x470;
    DpmiSwitchToProtectedMode();
}

static int dosx_bios_selector(void)
{
    extern void DpmiCpu40BindDescriptorTables(void);
    extern void SetShadowDescriptorEntries(USHORT, USHORT);
    extern LDT_ENTRY *Ldt;
    extern USHORT LdtMaxSel;
    extern ULONG Cpu40GdtShadowAddress;
    extern ULONG c_getDS_BASE(void), c_getDS_LIMIT(void);
    extern ULONG c_getLDT_BASE(void), c_getLDT_LIMIT(void);
    extern USHORT c_getLDT_SELECTOR(void);
    extern NTSTATUS VdmQueryFreeVirtualMemory(PULONG, PULONG);
    extern NTSTATUS VdmAllocateVirtualMemory(PULONG, ULONG, BOOL);
    extern NTSTATUS VdmFreeVirtualMemory(ULONG);
    ULONG firstGdt, firstLdt, available, largest, reserved;
    const ULONG tableBytes=2*TestDosxTableBytes;
    ULONG *guest=(ULONG *)c_GetPhyAdd(0x4000);
    ZeroMemory(guest,0x100);
    guest[0x40/4]=0x00001234; guest[0x44/4]=0x0000f205;
    c_setPE(1);c_setCPL(0);c_setGDT_BASE_LIMIT(0x4000,0xff);
    c_setDS(0x40);
    if(c_getDS_BASE()!=0x50000 || c_getDS_LIMIT()!=0x1234)return 0;
    IntelBase=(ULONG)c_GetPhyAdd(0);
    c_sas_disable_20_bit_wrapping();
    Ldt=(LDT_ENTRY *)c_GetPhyAdd(0x5000);LdtMaxSel=0xf8;
    ZeroMemory(Ldt,0x100);
    Ldt[0x80>>3].BaseLow=0x3456;
    FillMemory(&Ldt[0x40>>3],sizeof(LDT_ENTRY),0xc5);
    Cpu40GdtShadowAddress=0;
    if(VdmQueryFreeVirtualMemory(&available,&largest)!=0 || !largest ||
        VdmAllocateVirtualMemory(&reserved,largest,FALSE)!=0)return 0;
    c_setLDT_SELECTOR(4);
    DpmiCpu40BindDescriptorTables();
    if(VdmFreeVirtualMemory(reserved)!=0 || c_getLDT_SELECTOR()!=0 ||
        Cpu40GdtShadowAddress)return 0;
    {
        extern USHORT DpmiCpu40GetDosxIdtDescriptor(PULONG);
        /* No shadow. IVT 22h/23h can look like a present descriptor at 88h. */
        ULONG *ivt=(ULONG *)c_GetPhyAdd(0x88), saved[2], base=0xfeedface;
        USHORT limit;
        CopyMemory(saved,ivt,sizeof(saved));
        ivt[0]=0x18000800; ivt[1]=0x1700f200;
        limit=DpmiCpu40GetDosxIdtDescriptor(&base);
        CopyMemory(ivt,saved,sizeof(saved));
        if(limit || base!=0xfeedface)return 0;
    }
    /* Free decommits pages. Recreate already backed, nonzero guest RAM. */
    if(largest<tableBytes || !VirtualAlloc((PVOID)(IntelBase+reserved),
        tableBytes,MEM_COMMIT,PAGE_READWRITE))return 0;
    FillMemory((PVOID)(IntelBase+reserved),tableBytes,0xa5);
    /* Previously committed RAM may contain a usable, unpublished selector. */
    CopyMemory((PVOID)(IntelBase+reserved+tableBytes/2+0x80),guest+0x40/4,8);
    {
        extern void DpmiInitDosxRM(void);
        extern USHORT c_getES(void),c_getDX(void);
        USHORT *info=(USHORT *)c_GetPhyAdd(0x6000);
        ZeroMemory(info,96);
        /* Packed DOSX_RM_INIT_INFO from dxboot.asm, InitialLDTSeg and InitialLDTSize. */
        info[25]=0x500; info[26]=0xf8;
        c_setPE(0); c_setDS(0x600); c_setSI(0);
        c_setBX(0xface);c_setDX(0xcafe);c_setES(0x123);
        DpmiInitDosxRM();
        if(!Cpu40GdtShadowAddress || c_getLDT_SELECTOR()!=4 || Ldt!=(LDT_ENTRY *)c_GetPhyAdd(0x5000) || LdtMaxSel!=0xf8 ||
           c_getBX() || c_getDX() || c_getES())return 0;
        /* Reenter with another conventional table, then restore the first view. */
        firstGdt=Cpu40GdtShadowAddress;
        info[25]=0x700; DpmiInitDosxRM();
        if(Ldt!=(LDT_ENTRY *)c_GetPhyAdd(0x7000) || Cpu40GdtShadowAddress!=firstGdt)return 0;
        info[25]=0x500; DpmiInitDosxRM();
        if(Ldt!=(LDT_ENTRY *)c_GetPhyAdd(0x5000) || Cpu40GdtShadowAddress!=firstGdt)return 0;
        c_setPE(1);
    }
    firstGdt=Cpu40GdtShadowAddress; firstLdt=c_getLDT_BASE();
    {
        int stale=c_setDS(0x87);
        char line[80];
        wsprintfA(line,"DOSX unpublished selector load=%d\n",stale);report(line);
        if(!stale)return 0;
    }
    if(firstGdt!=reserved || firstLdt-firstGdt>tableBytes-0x88 ||
        ((LDT_ENTRY *)(IntelBase+firstGdt))[0x80>>3].BaseLow!=0x3456 ||
        ((LDT_ENTRY *)(IntelBase+firstLdt))[0x80>>3].BaseLow!=0)return 0;
    if(firstLdt!=firstGdt+c_getLDT_LIMIT()+1)return 0;
    c_setGDT_BASE_LIMIT(Cpu40GdtShadowAddress,0xff);c_setCPL(3);
    c_setDS(0x40);
    if(c_getDS_BASE()!=0x400 || c_getDS_LIMIT()!=0xffff ||
        Ldt[0x40>>3].BaseLow!=0xc5c5)return 0;
    /* A real WOW update of LDT 0047 must not overwrite fixed GDT 0040. */
    Ldt[0x40>>3] = ((LDT_ENTRY *)(IntelBase+Cpu40GdtShadowAddress))[0x40>>3];
    Ldt[0x40>>3].LimitLow=0x123;
    SetShadowDescriptorEntries(0x40,1);
    c_setDS(0x40);
    if(c_getDS_BASE()!=0x400 || c_getDS_LIMIT()!=0xffff ||
        ((LDT_ENTRY *)(IntelBase+firstLdt))[0x40>>3].LimitLow!=0x123)return 0;
    {
        extern void SetDescriptorBase(USHORT, ULONG);
        extern USHORT LdtSel;
        /* Map the editable LDT and change a selector already cached in DS. */
        LdtSel=0x97;
        Ldt[LdtSel>>3]=Ldt[0x40>>3];
        Ldt[LdtSel>>3].BaseLow=0x5000;
        SetShadowDescriptorEntries(0x90,1);
        c_setDS(0x47);
        if(c_getDS_BASE()!=0x400 || c_getDS_LIMIT()!=0x123)return 0;
        SetDescriptorBase(0x47,0x23450);
        {char msg[110];wsprintfA(msg,"DOSX LDT baseLow=%x cached DS=%lx\n",
            ((LDT_ENTRY *)(IntelBase+firstLdt))[0x40>>3].BaseLow,c_getDS_BASE()); report(msg);}
        if(c_getDS_BASE()!=0x23450 || c_getDS_LIMIT()!=0x123)return 0;
        {
            extern PUCHAR DpmiMapString(USHORT,ULONG,USHORT *);
            PUCHAR src=c_GetPhyAdd(0x23450);
            USHORT length=0;
            PUCHAR dst;
            char msg[80];
            CopyMemory(src,"XYZ",4);
            dst=DpmiMapString(0x47,0,&length);
            wsprintfA(msg,"DOSX mapped string same=%d length=%u\n",dst==src,length); report(msg);
            if(dst!=src || length!=8)return 0;
        }
        c_setDS(0x40);
        if(c_getDS_BASE()!=0x400 || c_getDS_LIMIT()!=0xffff)return 0;
    }
    c_setGDT_BASE_LIMIT(0x4000,0xff);
    c_setDS(0x40);
    if(c_getDS_BASE()!=0x50000 || c_getDS_LIMIT()!=0x1234)return 0;
    /* DOSX republishes SEL_IDT through the descriptor writer after binding.
     * The second bind retains the existing GDT until explicit publication. */
    {
        extern USHORT DpmiCpu40GetDosxIdtDescriptor(PULONG);
        LDT_ENTRY *idt = &Ldt[0x88 >> 3];
        ULONG base;
        if (DpmiCpu40GetDosxIdtDescriptor(&base)) return 0;
        idt->BaseLow = 0x9000;
        idt->LimitLow = 0x7ff;
        idt->HighWord.Bytes.Flags1 = 0xf2;
        SetShadowDescriptorEntries(0x88, 1);
        if (DpmiCpu40GetDosxIdtDescriptor(&base) != 0x7ff ||
            base != 0x9000) return 0;
        idt->BaseLow = 0xa000;
        /* InitLDT maps the DOSX LDT alias through the already bound LDTR. */
        Ldt[0xd0>>3]=Ldt[0x90>>3];
        SetShadowDescriptorEntries(0xd0,1);
        {
            extern void DpmiInitLDT(void), c_setECX(ULONG), c_setEDI(ULONG);
            extern void LSL(ULONG *,ULONG);
            ULONG limit=0;
            LSL(&limit,0xd7);
            if(limit!=0x123)return 0;
            c_setEAX(0xd7); c_setECX(limit); c_setEDI(0xe0);
            DpmiInitLDT();
            if(Ldt!=(LDT_ENTRY *)c_GetPhyAdd(0x5000) || c_getLDT_BASE()!=firstLdt)return 0;
        }
        if(c_getLDT_SELECTOR()!=4 || c_getLDT_LIMIT()!=firstLdt-firstGdt-1)return 0;
        report("PASS InitLDT via DOSX alias\n");
        c_setLDT_SELECTOR(0);
        c_setLDT_BASE_LIMIT(0,0);
        {
            extern void DpmiInitDosxRM(void);
            c_setPE(0);c_setDS(0x600);c_setSI(0);
            DpmiInitDosxRM();
            c_setPE(1);
        }
        if(c_getLDT_SELECTOR()!=4 || c_getLDT_LIMIT()!=firstLdt-firstGdt-1)return 0;
        if(Cpu40GdtShadowAddress!=firstGdt ||
            c_getLDT_BASE()!=firstLdt)return 0;
        if (DpmiCpu40GetDosxIdtDescriptor(&base) != 0x7ff || base != 0x9000) return 0;
        idt->HighWord.Bits.Pres = 0;
        SetShadowDescriptorEntries(0x88, 1);
        if (DpmiCpu40GetDosxIdtDescriptor(&base)) return 0;
        idt->HighWord.Bits.Pres = 1;
        idt->LimitLow = 0x7fe;
        SetShadowDescriptorEntries(0x88, 1);
        if (DpmiCpu40GetDosxIdtDescriptor(&base)) return 0;
        idt->LimitLow = 0x7ff;
        SetShadowDescriptorEntries(0x88, 1);
        if (DpmiCpu40GetDosxIdtDescriptor(&base) != 0x7ff ||
            base != 0xa000) return 0;
        {
            /* Publish through INT 31h functions 0008h and 0009h. */
            extern void (*DpmiMajorFunctionTable[])(void);
            extern void c_setECX(ULONG);
            static const ULONG values[]={0x7fe,0x7ff,0x10000,0x100fff,0x7ff,0x72,0xf2};
            unsigned i;
            for(i=0;i<sizeof(values)/sizeof(values[0]);++i){
                BOOL valid=i!=0 && i!=5;
                c_setEAX(i<5 ? 8 : 9); c_setBX(0x8f);
                c_setECX(i<5 ? values[i]>>16 : values[i]); c_setDX((USHORT)values[i]);
                c_setCF(0);
                DpmiMajorFunctionTable[0]();
                base=0xfeedface;
                if(c_getCF() || DpmiCpu40GetDosxIdtDescriptor(&base)!=(valid ? 0x7ff : 0) ||
                    base!=(valid ? 0xa000 : 0xfeedface))return 0;
            }
        }
        report("PASS DOSX IDT bind, rebind, absent, short and republished descriptor\n");
    }
    {
        extern void DpmiSwitchToRealMode(void), DpmiSwitchToProtectedMode(void);
        extern void switch_to_real_mode(void), switch_to_protected_mode(void);
        extern ULONG c_getGDT_BASE(void);
        extern USHORT DosxRmCodeSegment, DosxStackSegment, DosxRmCodeSelector, c_getDS(void);
        extern ULONG c_getESP(void), c_getSS_BASE(void), c_getCS_BASE(void);
        USHORT frame[]={0x1800,0x123,0x1700,0x345,0x1600};
        /* dxutil.asm EnterProtectedMode uses SEL_DXDATA and SEL_DXCODE with STD_RING. */
        USHORT pm[]={0xb7,0x80,0,0xb7,0x345,0,0xcf};
        extern int c_getCPL(void), c_setGS(USHORT);
        extern ULONG c_getES_LIMIT(void), c_getSS_LIMIT(void), c_getFS_LIMIT(void), c_getGS_LIMIT(void);
        extern USHORT c_getSS_AR(void);
        unsigned big;
        for(big=0;big<2;++big) {
            Ldt[0x40>>3].HighWord.Bits.Default_Big=big;
            SetShadowDescriptorEntries(0x40,1);
            c_setDS(0x47); c_setES(0x47); c_setSS(0x47); c_setFS(0x47); c_setGS(0x47);
            if(c_getCPL()!=3 || !!(c_getSS_AR()&0x4000)!=big || c_getSS_LIMIT()!=0x123 ||
                c_getDS_LIMIT()!=0x123 || c_getES_LIMIT()!=0x123 ||
                c_getFS_LIMIT()!=0x123 || c_getGS_LIMIT()!=0x123)return 0;
            DosxRmCodeSegment=0x1600; DosxStackSegment=0x1700; DosxRmCodeSelector=0x9f;
            Ldt[0x98>>3]=Ldt[0x40>>3];
            Ldt[0x98>>3].HighWord.Bytes.Flags1=0xfa;
            Ldt[0x98>>3].BaseLow=0x8000;
            SetShadowDescriptorEntries(0x98,1);
            c_setESP(0x12340080);
            DpmiSwitchToRealMode();
            if(c_getCS()!=0x1600 || c_getCS_BASE()!=0x16000)return 0;
            if(c_getCPL()!=0 || (c_getCR0()&1) || (c_getSS_AR()&0x4000) ||
                c_getSS_LIMIT()!=0xffff || c_getDS_LIMIT()!=0xffff ||
                c_getES_LIMIT()!=0xffff || c_getFS_LIMIT()!=0xffff ||
                c_getGS_LIMIT()!=0xffff)return 0;
            c_setSS(0x1700); c_setESP(0x80);
            DpmiSwitchToProtectedMode();
            if(c_getCPL()!=3 || !(c_getCR0()&1) || c_getCS()!=0x9f ||
                c_getCS_BASE()!=0x28000 || c_getSS()!=0x47 || c_getSS_BASE()!=0x23450 ||
                c_getSS_LIMIT()!=0x123 || c_getESP()!=0x12340080)return 0;
            {
                extern void (*ApiXlatTable[])(void);
                extern void DpmiXlatInt21Call(void);
                extern ULONG c_getES_BASE(void);
                void (*saved)(void)=ApiXlatTable[1];
                USHORT stub[]={0x47,0x40,0x9f,2};
                c_setES(0x47);
                c_setESP(0x80);
                CopyMemory(c_GetPhyAdd(0x23450+0x80),stub,sizeof(stub));
                c_setEAX(0x0100);
                real_reload=0;
                ApiXlatTable[1]=dos_reload_segments;
                DpmiXlatInt21Call();
                ApiXlatTable[1]=saved;
                if(!real_reload || c_getESP()!=0x88 || c_getDS_BASE()!=0x23450 ||
                   c_getES_BASE()!=0x23450 || c_getDS_LIMIT()!=0x123 || c_getES_LIMIT()!=0x123)return 0;
            }
        }
        c_setESP(0x80);
        CopyMemory(c_GetPhyAdd(0x23450+0x80),frame,sizeof(frame));
        switch_to_real_mode();
        if(c_getCPL()!=0 || (c_getCR0()&1) || c_getDS()!=0x1800 ||
            c_getSS()!=0x1700 || c_getESP()!=0x123 || c_getEIP()!=0x345 ||
            c_getCS()!=0x1600 || c_getCS_BASE()!=0x16000)return 0;

        Ldt[0xb0>>3]=Ldt[0x40>>3];
        Ldt[0xc8>>3]=Ldt[0x98>>3];
        SetShadowDescriptorEntries(0xb0,1);
        SetShadowDescriptorEntries(0xc8,1);
        CopyMemory(c_GetPhyAdd(0x17000+0x123),pm,sizeof(pm));
        switch_to_protected_mode();
        if(c_getCS()!=0xcf || c_getSS()!=0xb7 || c_getDS()!=0xb7 ||
            c_getCS_BASE()!=0x28000 || c_getDS_BASE()!=0x23450 ||
            (c_getCR0()&0x80000000))return 0;

        if(!mvdm_softpc_wow_page_domain_enter() ||
            !mvdm_softpc_wow_page_domain_activate_wow_context())return 0;
        DosxRmCodeSelector=0xcf;
        /* The flat ring-3 descriptor is present only in the selected WOW GDT. */
        if(c_setSS(0x23))return 0;
        c_setESP(0x234d0);
        DpmiSwitchToRealMode();
        c_setSS(0x1700); c_setSP(0x80);
        DpmiSwitchToProtectedMode();
        if(!mvdm_softpc_wow_page_domain_owns_gdt(firstGdt) ||
           c_getSS()!=0x23 || c_getSS_BASE()!=0 || c_getSS_LIMIT()!=0xffffffffu ||
           c_getESP()!=0x234d0)return 0;
        report("PASS WOW flat SS reloaded from selected GDT\n");
        if(c_setSS(0xb7))return 0;
        c_setESP(0x80);
        DpmiSwitchToRealMode();
        if(c_getGDT_BASE()!=firstGdt || (c_getCR0()&0x80000000))return 0;
        DpmiSwitchToProtectedMode();
        if(!mvdm_softpc_wow_page_domain_owns_gdt(firstGdt) ||
            c_getSS()!=0xb7 || c_getCS()!=0xcf || c_getESP()!=0x80)return 0;
        CopyMemory(c_GetPhyAdd(0x23450+0x80),frame,sizeof(frame));
        switch_to_real_mode();
        if(c_getGDT_BASE()!=firstGdt || (c_getCR0()&0x80000000))return 0;
        switch_to_protected_mode();
        if(!mvdm_softpc_wow_page_domain_owns_gdt(firstGdt) ||
            c_getCS_BASE()!=0x28000 || c_getSS_BASE()!=0x23450 ||
            c_getDS()!=0xb7 || c_getEIP()!=0x345)return 0;
        {
            extern void DpmiInitIDT(void);
            extern void *Idt;
            extern void DpmiInitPmStackInfo(void);
            LockedPMStackCount=1;
            c_setES(0xb7);
            DpmiInitPmStackInfo();
            if(LockedPMStackSel!=0xb7 || LockedPMStackCount)return 0;
            c_setEAX(0x8f);
            c_setBX(0);
            DpmiInitIDT();
            if(Idt!=c_GetPhyAdd(0xa000) || c_getGDT_BASE()==firstGdt)return 0;
            c_setEIP(0x20);
            *c_GetPhyAdd(0x28020)=0xfa;
            c_setIF(1);
            if(!DpmiFaultHandler(13,0) || c_getEIP()!=0x21 ||
                (c_getEFLAGS()&0x200))return 0;
            report("PASS WOW DOSX CLI dispatch\n");
        }
        report("PASS WOW DOSX internal and BOP page restoration\n");
    }
    report("PASS DOSX BIOS descriptor publication and original guest GDT0040 ownership\n");
    return 1;
}
extern void (*BIOS[])(void);
extern uint32_t c_sas_dw_at(uint32_t), c_getEDX(void), c_getCR2(void);
extern uint16_t c_sas_w_at(uint32_t);
extern void phy_w32(uint32_t, uint32_t);

static BOOL bios_read_page_in(unsigned long vector, unsigned long error)
{
    if (vector != 14 || (error & 3) || c_getCR2() != 0x4000 || ++test_fault != 1)
        ExitProcess(41);
    frame_fault_eip = c_getEIP();
    phy_w32(0x2010, 0x4007);
    c_setCR3(0x1000);
    return TRUE;
}

static int protected_bios_read(unsigned width)
{
    /* Legacy Device_Init with two LDT selectors, then return to the fixture. */
    static const unsigned char init[] = {
        0x66,0xb8,1,0,0,0, 0xbb,0x0f,0, 0xb9,0x17,0, 0xba,0x66,0,
        0xc4,0xc4,0xb1, 0xc4,0xc4,0xfe
    };
    uint32_t i, value;
    char line[100];

    if (!compat_vm_services_initialize(&BIOS[COMPAT_VM_DEVICE_BOP]) ||
        mvdm_softpc_firmware_read_embedded_rom("bios1.rom", c_GetPhyAdd(0xf0000), 65536) < 0x30d7)
        return 0;
    c_setGDT_BASE_LIMIT(0x6000, 39);
    c_setLDT_SELECTOR(0x28);
    c_setLDT_BASE_LIMIT(0x7000, 39);
    phy_w32(0x6018, 0xffff); phy_w32(0x601c, 0x0000fa00);
    phy_w32(0x6020, 0xffff); phy_w32(0x6024, 0x0000f300);
    CopyMemory(c_GetPhyAdd(0x3000), init, sizeof(init));
    c_setPE(1); c_setCPL(3);
    c_setCS(0x1b); c_setSS(0x23); c_setDS(0x23);
    c_setSP(0x9000); c_setEIP(0x3000);
    c_cpu_simulate();
    if (c_getEDX() != (102u << 16)) return 0;

    /* Leave only the operand page absent. The ROM instruction must retry. */
    for (i = 0; i < 512; ++i) phy_w32(0x2000 + i * 4, i * 4096 + 7);
    phy_w32(0x1000, 0x2007);
    phy_w32(0x4000, 0x12345678);
    phy_w32(0x2010, 0);
    c_setCR3(0x1000); c_setPG(1);
    VdmInstallFaultHandler((void *)bios_read_page_in);
    value = width == 2 ? c_sas_w_at(0x4000) : c_sas_dw_at(0x4000);
    VdmInstallFaultHandler(NULL);
    wsprintfA(line, "PM_BIOS width=%u value=%08lx faults=%u ip=%lx\n",
        width, (ULONG)value, test_fault, (ULONG)frame_fault_eip);
    report(line);
    return test_fault == 1 && frame_fault_eip == (width == 2 ? 0x30c0 : 0x30d0) &&
        value == (width == 2 ? 0x5678 : 0x12345678);
}

typedef int (*monitor_probe)(void);

static monitor_probe repeatable_probe(int id) {
    if (id>=160 && id<=167) return v86_explicit_software_int;
    if ((id>=93 && id<=101) || (id>=104 && id<=106) ||
        (id>=150 && id<=153) || id==155 || id==156) return dpmi_remapped_code_page;
    return NULL;
}

int main(int argc, char **argv) {
    ntvdm_exe_session owner;
    int ok;
    test_case=argc>1 ? atoi(argv[1]) : -1;
    if (!ntvdm_exe_dpmi_initialize() ||
            !compat_worker_monitor_bind_tib(&VdmTib) ||
            !compat_worker_monitor_bind_current_thread()) return 6;
    ntvdm_exe_session_initialize(&owner, 412);
    if (!ntvdm_exe_session_activate(&owner) || !ntvdm_exe_session_thread_bind(&owner) || !setup_global_data_ptr()) return 2;
    if (!compat_worker_ccpu_wait_begin()) return 3;
    /* The WOW shared USER table and paging structures need more than 2 MiB. */
    sas_init(test_case==186 ? 0x800000 : 0x200000);
    if (!ntvdm_exe_session_guest_memory_begin(&owner)) return 4;
    setup_vga_globals();c_cpu_init();
    if (repeatable_probe(test_case)) {
        monitor_probe probe=repeatable_probe(test_case);
        LARGE_INTEGER frequency, start, end;
        int i;
        QueryPerformanceFrequency(&frequency);
        for (i=1; i<argc; ++i) {
            char line[80];
            test_case=atoi(argv[i]);
            if (repeatable_probe(test_case)!=probe) return 5;
            QueryPerformanceCounter(&start);
            if (!probe()) return 1;
            QueryPerformanceCounter(&end);
            wsprintfA(line,"pass=%d us=%lu\n",test_case,
                (ULONG)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart));
            report(line);
        }
        return 0;
    }
    if (argc!=2) return 5;
    if(test_case==192 || test_case==193) ok=protected_bios_read(test_case==192 ? 2 : 4);
    else if(test_case==189 || test_case==190) ok=dpmi_scalar_matrix();
    else if(test_case==188) ok=dpmi_int31_return_frame();
    else if(test_case==187) ok=dpmi_shared_stack_frame() && dpmi_callback_flags();
    else if(test_case==186) ok=dosx_bios_selector();
    else if(test_case==185) ok=dpmi_ownership_rejection();
    else if(test_case==183) ok=dpmi_irq_boundary();
    else if(test_case==182) ok=dpmi_decode_boundaries();
    else if(test_case==181 || test_case==191) ok=dpmi_scalar_matrix();
    else if(test_case>=177 && test_case<=180) ok=dpmi_completed_instruction();
    else if(test_case>=173 && test_case<=176) ok=protected_cursor_copy_loop();
    else if(test_case>=168 && test_case<=172) ok=protected_monitor_ownership();
    else if(test_case==148 || test_case==149) ok=protected_fault_decline_cpu();
    else if(test_case==107 || test_case==108) ok=dpmi_faulting_decode_page();
    else if(test_case==145) ok=v86_a20_word_ram_control();
    else if(test_case==146) ok=vdd_sas_unbound_control();
    else if(test_case==154) ok=dpmi_remapped_decode_fallback();
    else if(test_case==102 || test_case==103) ok=monitor_v86_mode_boundary();
    else if(test_case>=113 && test_case<=115) ok=broadcast_debug_execution();
    else if((test_case>=109 && test_case<=112) || test_case==117) ok=restored_debug_execution();
    else return 5;
    return ok ? 0 : 1;
}
