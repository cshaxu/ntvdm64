/* Actual selected wcall16.c / CallBack16, with controlled resolver and CPU
 * boundaries. No guest execution is required. */
#include "precomp.h"
#include "../../../src/compat/xp-abi/wow_callback_frame_lease.h"
#include <stdio.h>

static compat_runtime_support_teb mvdm_host_wow32_test_teb;
static TD mvdm_host_wow32_test_task;
static PVDMFRAME mvdm_host_wow32_test_caller;
static PCBVDMFRAME mvdm_host_wow32_test_outbound, mvdm_host_wow32_test_returned;
static unsigned mvdm_host_wow32_test_resolutions, mvdm_host_wow32_test_simulations, mvdm_host_wow32_test_fail_at, mvdm_host_wow32_test_errors;
static WORD mvdm_host_wow32_test_ss_value, mvdm_host_wow32_test_sp_value, mvdm_host_wow32_test_ip_value;
static DWORD mvdm_host_wow32_test_source_stack = 0x17871000, mvdm_host_wow32_test_return_stack = 0x17972000;
BOOL fWowMode = TRUE;
/* Link-only storage required by the complete translation unit's GetExePtr16;
 * this fixture never calls that service or claims its cache behavior. */
HMODCACHE ghModCache[CHMODCACHE];
/* Unselected services from the complete XP translation unit must never be
 * mistaken for successful frame behavior in this resolver-only fixture. */
VPVOID FASTCALL stackalloc16(UINT bytes) { (void)bytes; ExitProcess(94); return 0; }
VOID FASTCALL StackFree16(UINT bytes) { (void)bytes; ExitProcess(94); }
VOID Ssync_WOW_CommDlg_Structs(PCOMMDLGTD td, BOOL direction, VPVOID ip)
{ (void)td; (void)direction; (void)ip; ExitProcess(94); }

compat_runtime_popennt_support_teb NTAPI opennt_support_current_teb(VOID) { return &mvdm_host_wow32_test_teb; }
USHORT __cdecl getSP(void) { return mvdm_host_wow32_test_sp_value; }
USHORT __cdecl getSS(void) { return mvdm_host_wow32_test_ss_value; }
USHORT __cdecl getIP(void) { return mvdm_host_wow32_test_ip_value; }
void __cdecl setSP(USHORT value) { mvdm_host_wow32_test_sp_value=value; }
void __cdecl setIP(USHORT value) { mvdm_host_wow32_test_ip_value=value; }
void __cdecl setSS(USHORT value) { mvdm_host_wow32_test_ss_value=value; }

static void mvdm_host_wow32_test_protect(void *page, DWORD access)
{
    DWORD old;
    if(!VirtualProtect(page,4096,access,&old)) ExitProcess(90);
}
PVOID FASTCALL GetPModeVDMPointerAssert(DWORD address)
{
    ++mvdm_host_wow32_test_resolutions;
    if(mvdm_host_wow32_test_resolutions==mvdm_host_wow32_test_fail_at) RaiseException(0xe4470002,0,0,NULL);
    switch(mvdm_host_wow32_test_resolutions) {
    case 1:
        if(address!=mvdm_host_wow32_test_source_stack) ++mvdm_host_wow32_test_errors;
        return mvdm_host_wow32_test_caller;
    case 2:
        if(address!=((mvdm_host_wow32_test_source_stack-sizeof(CBVDMFRAME))&~1u)) ++mvdm_host_wow32_test_errors;
        /* Same present stack selector: no guest call between these resolutions. */
        return mvdm_host_wow32_test_outbound;
    case 3:
        if(address!=mvdm_host_wow32_test_return_stack) ++mvdm_host_wow32_test_errors;
        return mvdm_host_wow32_test_returned;
    default: ++mvdm_host_wow32_test_errors; RaiseException(0xe4470003,0,0,NULL); return NULL;
    }
}

void __cdecl host_simulate(void)
{
    ++mvdm_host_wow32_test_simulations;
    if(mvdm_host_wow32_test_outbound->wTDB!=0x1237 || mvdm_host_wow32_test_outbound->wLocalBP!=0x5678 ||
        mvdm_host_wow32_test_outbound->vpStack!=mvdm_host_wow32_test_source_stack || mvdm_host_wow32_test_outbound->wRetID!=RET_ENUMWINDOWPROC)
        ++mvdm_host_wow32_test_errors;
    /* Guest return is represented by a fresh mapping and different VP.
     * No physical CCPU execution or relocation is claimed by this witness. */
    *mvdm_host_wow32_test_returned=*mvdm_host_wow32_test_outbound;
    mvdm_host_wow32_test_returned->wAX=0xabcd;mvdm_host_wow32_test_returned->wDX=0x1234;
    mvdm_host_wow32_test_protect(mvdm_host_wow32_test_outbound,PAGE_NOACCESS);
    mvdm_host_wow32_test_ss_value=HIWORD(mvdm_host_wow32_test_return_stack);mvdm_host_wow32_test_sp_value=LOWORD(mvdm_host_wow32_test_return_stack);
    mvdm_host_wow32_test_ip_value=0x9999;
}
/* Observe the original exported flush call; this fixture does not emulate SAS. */
static unsigned mvdm_host_wow32_test_flush_calls;
static ULONG mvdm_host_wow32_test_flush_address;
static USHORT mvdm_host_wow32_test_flush_size;
static PBYTE mvdm_host_wow32_test_flush_buffer;
static BOOL mvdm_host_wow32_test_flush_mode;
BOOL __cdecl Sim32FlushVDMPointer(ULONG address, USHORT size, PBYTE buffer, BOOL mode)
{
    ++mvdm_host_wow32_test_flush_calls;
    mvdm_host_wow32_test_flush_address=address;mvdm_host_wow32_test_flush_size=size;mvdm_host_wow32_test_flush_buffer=buffer;mvdm_host_wow32_test_flush_mode=mode;
    return TRUE;
}
int __cdecl main(void)
{
    unsigned test, address_evaluations=0, size_evaluations=0, pointer_evaluations=0;
    if (!FLUSHVDMCODEPTR(++address_evaluations, ++size_evaluations,
            (++pointer_evaluations, (PBYTE)NULL)) ||
        address_evaluations!=1 || size_evaluations!=1 || pointer_evaluations!=1 || mvdm_host_wow32_test_flush_calls!=1 || mvdm_host_wow32_test_flush_address!=1 ||
        mvdm_host_wow32_test_flush_size!=1 || mvdm_host_wow32_test_flush_buffer!=NULL || !mvdm_host_wow32_test_flush_mode)
        return 91;
    puts("WOW_ORIGINAL_FLUSH_OK argument_evaluation=1 provider_calls=1");

    mvdm_host_wow32_test_caller=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    mvdm_host_wow32_test_outbound=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    mvdm_host_wow32_test_returned=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!mvdm_host_wow32_test_caller || !mvdm_host_wow32_test_outbound || !mvdm_host_wow32_test_returned)return 1;
    mvdm_host_wow32_test_teb.WOW32Reserved=&mvdm_host_wow32_test_task;
    for(test=0;test!=4;++test) {
        DWORD output=0xdeadbeef, exception=0; PARM16 args={0};
        mvdm_host_wow32_test_protect(mvdm_host_wow32_test_caller,PAGE_READWRITE);mvdm_host_wow32_test_protect(mvdm_host_wow32_test_outbound,PAGE_READWRITE);
        ZeroMemory(&mvdm_host_wow32_test_task,sizeof(mvdm_host_wow32_test_task));ZeroMemory(mvdm_host_wow32_test_caller,sizeof(*mvdm_host_wow32_test_caller));
        ZeroMemory(mvdm_host_wow32_test_outbound,sizeof(*mvdm_host_wow32_test_outbound));ZeroMemory(mvdm_host_wow32_test_returned,sizeof(*mvdm_host_wow32_test_returned));
        mvdm_host_wow32_test_task.vpStack=mvdm_host_wow32_test_source_stack;mvdm_host_wow32_test_task.htask16=0x1237;
        mvdm_host_wow32_test_task.cStackAlloc16=0;
        mvdm_host_wow32_test_caller->wTDB=mvdm_host_wow32_test_task.htask16;mvdm_host_wow32_test_caller->wLocalBP=0x5678;
        mvdm_host_wow32_test_resolutions=mvdm_host_wow32_test_simulations=mvdm_host_wow32_test_errors=0;mvdm_host_wow32_test_fail_at=test;mvdm_host_wow32_test_ip_value=0x1111;
        __try {
            if(!CallBack16(RET_ENUMWINDOWPROC,&args,0x15070020,&output))return 2;
        } __except(GetExceptionCode()==0xe4470002 ?
            EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
            exception=GetExceptionCode();
        }
        if(mvdm_host_wow32_test_errors)return 3;
        if(!test) {
            if(exception || mvdm_host_wow32_test_resolutions!=3 || mvdm_host_wow32_test_simulations!=1 ||
                output!=0x1234abcd || mvdm_host_wow32_test_task.vpStack!=mvdm_host_wow32_test_source_stack || mvdm_host_wow32_test_ip_value!=0x1111)
                return 4;
        } else if(exception!=0xe4470002 || mvdm_host_wow32_test_resolutions!=test ||
            mvdm_host_wow32_test_simulations!=(test==3 ? 1u:0u) || output!=0xdeadbeef) return 5;
        printf("ORIGINAL_CALLBACK_FRAME phase=%u resolve=%u simulate=%u output=%08lx exception=%08lx\n",
            test,mvdm_host_wow32_test_resolutions,mvdm_host_wow32_test_simulations,output,exception);
    }
    VirtualFree(mvdm_host_wow32_test_caller,0,MEM_RELEASE);VirtualFree(mvdm_host_wow32_test_outbound,0,MEM_RELEASE);
    VirtualFree(mvdm_host_wow32_test_returned,0,MEM_RELEASE);
    puts("PASS selected CallBack16 frame/re-resolution/exception propagation/output preservation");
    return 0;
}
