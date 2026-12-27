#include "cpu.h"

/* Observe the guest calibration loop once when the PIC enables only IRQ0. */
static const WHV_REGISTER_NAME ntvdm_exe_cpu_debug[] = {WHvX64RegisterDr0,WHvX64RegisterDr6,WHvX64RegisterDr7};
static WHV_REGISTER_VALUE ntvdm_exe_cpu_saved[3];
static DWORD ntvdm_exe_cpu_target, ntvdm_exe_cpu_iterations;
static ULONGLONG ntvdm_exe_cpu_armed;
static HANDLE ntvdm_exe_cpu_pause_timer;

void ntvdm_exe_cpu_clock_reset(void)
{
    ntvdm_exe_cpu_target=0;
    if (ntvdm_exe_cpu_pause_timer) CloseHandle(ntvdm_exe_cpu_pause_timer);
    ntvdm_exe_cpu_pause_timer=NULL;
}

void ntvdm_exe_cpu_wait(LONGLONG us)
{
    if (us<=0 || us>1000) return;
    LARGE_INTEGER interval;
    interval.QuadPart=-10*us;
    if (!ntvdm_exe_cpu_pause_timer) ntvdm_exe_cpu_pause_timer=CreateWaitableTimerExW(NULL,NULL,2,TIMER_ALL_ACCESS);
    if (ntvdm_exe_cpu_pause_timer && SetWaitableTimer(ntvdm_exe_cpu_pause_timer,&interval,0,NULL,NULL,FALSE))
        WaitForSingleObject(ntvdm_exe_cpu_pause_timer,50);
}

static BOOL ntvdm_exe_cpu_restore(void)
{
    WHV_REGISTER_VALUE current[3];
    NTVDM_EXE_CHECK(WHvGetVirtualProcessorRegisters(NTVDM_EXE_VP,0,ntvdm_exe_cpu_debug,3,current));
    DWORD ip=ntvdm_exe_cpu_target;
    ntvdm_exe_cpu_target=0;
    if (current[0].Reg64!=ip || current[2].Reg64!=(ntvdm_exe_cpu_saved[2].Reg64|2)) return FALSE;
    NTVDM_EXE_CHECK(WHvSetVirtualProcessorRegisters(NTVDM_EXE_VP,0,ntvdm_exe_cpu_debug,3,ntvdm_exe_cpu_saved));
    return (current[1].Reg64&1)!=0;
}

BOOL ntvdm_exe_cpu_clock_hit(void)
{
    if (!ntvdm_exe_cpu_target || GET_CS_BASE()+GET_EIP()!=ntvdm_exe_cpu_target || !ntvdm_exe_cpu_restore()) return FALSE;
    ULONGLONG start=GetTickCount64();
    if (GET_IF() && GET_ECX()==ntvdm_exe_cpu_iterations)
        while (!(cpu_interrupt_map & (1|1<<14)) && GetTickCount64()-start<125)
            mvdm_softpc_ccpu_wait_for_event();
    return TRUE;
}

void ntvdm_exe_cpu_clock_mask(BOOL enabled)
{
    DWORD ip=GET_CS_BASE()+GET_EIP();
    if (ntvdm_exe_cpu_target && (ip-ntvdm_exe_cpu_target<48 || GetTickCount64()-ntvdm_exe_cpu_armed>500)) ntvdm_exe_cpu_restore();
    if (ntvdm_exe_cpu_target || !enabled || !GET_SR_AR_X(CS_REG) || GET_CPL() || (c_getEFLAGS()&0x100) || (ip&4095)>4048) return;
    WHV_TRANSLATE_GVA_RESULT tr;
    UINT64 pa;
    if (FAILED(WHvTranslateGva(NTVDM_EXE_VP,0,ip,WHvTranslateGvaFlagValidateExecute,&tr,&pa)) ||
        tr.ResultCode || pa+48>Length_of_M_area) return;
    const BYTE *code=CCPU_M+pa;
    for (int i=0;i<=40;i++) {
        if (code[i]!=0xb9) continue;
        memcpy(&ntvdm_exe_cpu_iterations,code+i+1,4);
        int loop=i+5+(code[i+5]==0x90);
        if (ntvdm_exe_cpu_iterations<0x4000 || code[loop]!=0xe2 || code[loop+1]!=0xfe) continue;
        NTVDM_EXE_CHECK(WHvGetVirtualProcessorRegisters(NTVDM_EXE_VP,0,ntvdm_exe_cpu_debug,3,ntvdm_exe_cpu_saved));
        if (ntvdm_exe_cpu_saved[2].Reg64&0xf20ff) return;
        WHV_REGISTER_VALUE trap[3];
        memcpy(trap,ntvdm_exe_cpu_saved,sizeof trap);
        ntvdm_exe_cpu_target=ip+loop;
        ntvdm_exe_cpu_armed=GetTickCount64();
        trap[0].Reg64=ntvdm_exe_cpu_target;
        trap[1].Reg64&=~1ull;
        trap[2].Reg64|=2;
        NTVDM_EXE_CHECK(WHvSetVirtualProcessorRegisters(NTVDM_EXE_VP,0,ntvdm_exe_cpu_debug,3,trap));
        return;
    }
}
