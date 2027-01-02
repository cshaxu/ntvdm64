#include "engine.h"
#include "cpu.h"
#ifndef NTVDM_EXE_CPU_TRACE
#define NTVDM_EXE_CPU_TRACE(message) ((void)0)
#define NTVDM_EXE_CPU_EXIT(event,pe) ((void)0)
#endif

lib_win32_whp_machine ntvdm_exe_cpu_machine;
static BOOL ntvdm_exe_cpu_wrap;
extern BOOL host_hwint_hook(IS32);
extern ULONG DelayIrqLine;
extern VDMVIRTUALICA VirtualIca[];
enum { NTVDM_EXE_ASYNC_IO=1<<12, NTVDM_EXE_RESET_CPU=1<<14, NTVDM_EXE_TIMER=1<<15 };

void ntvdm_exe_cpu_check(HRESULT hr)
{
    if (FAILED(hr)) {
        NTVDM_EXE_CPU_TRACE("failure WHP\n");
        ExitProcess(88);
    }
}

static void ntvdm_exe_cpu_reset(void)
{
    lib_win32_whp_close(&ntvdm_exe_cpu_machine);
    ntvdm_exe_cpu_wrap=FALSE;
    ntvdm_exe_cpu_clock_reset();
}

static void ntvdm_exe_cpu_map_memory(void)
{
    if (!NTVDM_EXE_VP) {
        NTVDM_EXE_CHECK(lib_win32_whp_open(&ntvdm_exe_cpu_machine,67));
        for (unsigned i=0;i<0x100000;i+=16384)
            if (i<0xa0000 || i>=0xc0000) NTVDM_EXE_CHECK(WHvMapGpaRange(NTVDM_EXE_VP,CCPU_M+i,i,16384,7));
        NTVDM_EXE_CHECK(WHvMapGpaRange(NTVDM_EXE_VP,CCPU_M+0x100000,0x100000,Length_of_M_area-0x100000,7));
    }
    if (ntvdm_exe_cpu_wrap==(BOOL)((IU32)SasWrapMask==0xfffff)) return;
    ntvdm_exe_cpu_wrap=!ntvdm_exe_cpu_wrap;
    NTVDM_EXE_CHECK(WHvUnmapGpaRange(NTVDM_EXE_VP,0x100000,65536));
    for (unsigned i=0;i<65536;i+=16384)
        NTVDM_EXE_CHECK(WHvMapGpaRange(NTVDM_EXE_VP,CCPU_M+i+(ntvdm_exe_cpu_wrap?0:0x100000),0x100000+i,16384,7));
}

static void ntvdm_exe_cpu_wake(void)
{
    lib_win32_whp_cancel(&ntvdm_exe_cpu_machine);
}

static LONGLONG ntvdm_exe_cpu_remaining(void)
{
    LARGE_INTEGER now;
    host_TimeStamp(&now);
    return qevNextDueTime.QuadPart-now.QuadPart;
}

static void ntvdm_exe_cpu_deadline(unsigned count)
{
    LARGE_INTEGER due;
    due.QuadPart=count ? ntvdm_exe_cpu_remaining()*-10 : 0;
    if (due.QuadPart>=0) due.QuadPart=-1;
    lib_win32_whp_deadline(&ntvdm_exe_cpu_machine,count?(FILETIME *)&due:NULL);
}

static void ntvdm_exe_cpu_events(void)
{
    if (c_cpu_take_event(NTVDM_EXE_TIMER)) host_timer_event();
    if (c_cpu_take_event(NTVDM_EXE_ASYNC_IO)) host_sigio_event();
    if (c_cpu_take_event(NTVDM_EXE_RESET_CPU)) c_cpu_reset();
    ntvdm_exe_cpu_map_memory();
    if (cpu_interrupt_map&NTVDM_EXE_IRQ) {
        HRESULT hr;
        BOOL ready=lib_win32_whp_interrupt_ready(&ntvdm_exe_cpu_machine,&hr);
        NTVDM_EXE_CHECK(hr);
        if (!ready || !GET_IF()) {
            WHV_REGISTER_NAME name=WHvX64RegisterDeliverabilityNotifications;
            WHV_REGISTER_VALUE notify={0};
            notify.DeliverabilityNotifications.InterruptNotification=1;
            NTVDM_EXE_CHECK(WHvSetVirtualProcessorRegisters(NTVDM_EXE_VP,0,&name,1,&notify));
        } else if (c_cpu_take_event(NTVDM_EXE_IRQ)) {
            IU32 hook;
            IS32 vector=ica_intack(&hook);
            if ((IU16)vector!=0xffff && !host_hwint_hook(vector)) {
                if (GET_PE()) NTVDM_EXE_CHECK(lib_win32_whp_interrupt(&ntvdm_exe_cpu_machine,(BYTE)vector,FALSE));
                else { EXT=EXTERNAL; do_intrupt((IU16)vector,FALSE,FALSE,0); }
            }
        }
    }
    if (c_cpu_q_ev_get_count() && qevNextDueTime.QuadPart && ntvdm_exe_cpu_remaining()<=0) dispatch_q_event();
}

static void ntvdm_exe_cpu_execute(void (*interpret)(long))
{
    ntvdm_exe_cpu_image v={0};
    /* The V86 ROM helpers save and restore DS:EDX around a linear address. */
    if (GET_VM() && GET_CS_SELECTOR()==0xf000 && !GET_DS_SELECTOR() &&
        GET_EIP()>=0x3080 && GET_EIP()<=0x30d0 && !(GET_EIP()&15) &&
        GET_EDX()>65535 && GET_EDX()<=0x10ffec) {
        unsigned segment=min(GET_EDX()>>4,65535u);
        SET_DS_SELECTOR((IU16)segment); SET_DS_BASE(segment<<4); SET_EDX(GET_EDX()-(segment<<4));
    }
    for (;;) {
        setjmp(*ccpu386ThrdExptnPtr());
        WHV_RUN_VP_EXIT_CONTEXT e;
        ntvdm_exe_cpu_events();
        ntvdm_exe_cpu_push(v);
        NTVDM_EXE_CHECK(lib_win32_whp_run(&ntvdm_exe_cpu_machine,&e));
        ntvdm_exe_cpu_pull(v);
        NTVDM_EXE_CPU_EXIT(e,GET_PE());
        long budget=1;
        switch (e.ExitReason) {
        case WHvRunVpExitReasonCanceled: case WHvRunVpExitReasonX64InterruptWindow: continue;
        case WHvRunVpExitReasonX64Halt:
            if (!cpu_interrupt_map && !c_cpu_q_ev_get_count()) mvdm_softpc_ccpu_wait_for_event();
            continue;
        case WHvRunVpExitReasonMemoryAccess:
            if (e.MemoryAccess.Gpa>=0xa0000 && e.MemoryAccess.Gpa<0xc0000) budget=1024;
            break;
        case WHvRunVpExitReasonX64IoPortAccess: {
            unsigned port=e.IoPortAccess.PortNumber;
            if (port==0x84) budget=512;
            else if (ntvdm_exe_cpu_vga_port(port)) budget=64;
            break;
        }
        case WHvRunVpExitReasonException: {
            BYTE vector=e.VpException.ExceptionType;
            if (vector==6) break; /* CPU40 decodes BOP and delivers genuine #UD. */
            if (vector==1 && ntvdm_exe_cpu_clock_hit()) continue;
            if (!vector) NTVDM_EXE_CPU_TRACE("divide at guest\n");
            NTVDM_EXE_CHECK(lib_win32_whp_interrupt(&ntvdm_exe_cpu_machine,vector,TRUE));
            continue;
        }
        default: NTVDM_EXE_CHECK(E_UNEXPECTED);
        }
        ULONG before=DelayIrqLine;
        if (CCPU_CR[0]&0x80000000u) flush_tlb();
        interpret(-budget);
        if (e.ExitReason==WHvRunVpExitReasonX64IoPortAccess && e.IoPortAccess.AccessInfo.IsWrite) {
            UINT16 port=e.IoPortAccess.PortNumber;
            if (port==0x21 && e.IoPortAccess.AccessInfo.AccessSize==1)
                ntvdm_exe_cpu_clock_mask(GET_PE()&&!GET_VM()&&VirtualIca[0].ica_imr==0xfe);
            if ((DelayIrqLine&~before&~1u) && port!=0x20 && port!=0xa0)
                ntvdm_exe_cpu_wait(ntvdm_exe_cpu_remaining());
        }
    }
}

void ntvdm_exe_cpu_attach(void)
{
    static const struct cpu_backend backend={ntvdm_exe_cpu_execute,ntvdm_exe_cpu_reset,ntvdm_exe_cpu_wake,ntvdm_exe_cpu_deadline,ntvdm_exe_cpu_batch};
    char mode[8];
    if (GetEnvironmentVariableA("WHP_EXPERIMENT_CPU",mode,sizeof mode)==3 && !strcmp(mode,"whp"))
        c_cpu_backend=&backend;
    NTVDM_EXE_CPU_TRACE(c_cpu_backend?"engine whp\n":"engine ccpu\n");
}

void ntvdm_exe_cpu_detach(void)
{
    c_cpu_backend=NULL;
    ntvdm_exe_cpu_reset();
}
