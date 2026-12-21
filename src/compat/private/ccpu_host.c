#include "compat/include/mvdm_cpu_access.h"

int verbose;
void mvdm_keyboard_reset_pending_irq(int pending)
{
    if(pending){
        const mvdm_cpu_access *cpu=mvdm_cpu_access_current();
        cpu->delay_interrupt(1,0,INFINITE);
        cpu->cancel_interrupt(0,1);
    }
}
void retrieve_descr_fields(BYTE *rights,ULONG *base,ULONG *limit,ULONG addr)
{
    USHORT attr;
    mvdm_cpu_access_current()->descriptor_fields(addr,base,limit,&attr);
    *rights=(BYTE)attr;
}
/* ADAPTER-SOFTPC-052: invalid vectors must stop at an actual processor breakpoint. */
void EDL_fast_bop(ULONG immed) { (void)immed; __debugbreak(); }
BYTE *c_sas_touch(ULONG addr,ULONG size)
{
    (void)addr;(void)size;
    __debugbreak();__assume(0);
}
ULONG c_VirtualiseInstruction(ULONG a,unsigned b,ULONG c,ULONG d)
{
    (void)a;(void)b;(void)c;(void)d;
    __debugbreak();__assume(0);
}
/* ADAPTER-SOFTPC-033 explicitly forbids yielding or scheduling at this hook. */
void ActivityCheckAfterTimeSlice(void) {}
