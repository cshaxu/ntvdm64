#include "compat/guest-memory/mvdm_cpu_access_interface.h"
int verbose;

void mvdm_keyboard_reset_pending_irq(int armed)
{
    if(!armed)return;
    const compat_guest_memory_cpu_access *machine=compat_guest_memory_cpu_access_current();
    machine->delay_interrupt(1,0,INFINITE);
    machine->cancel_interrupt(0,1);
}
void retrieve_descr_fields(BYTE *access,ULONG *address,ULONG *extent,ULONG index)
{
    USHORT flags;
    compat_guest_memory_cpu_access_current()->descriptor_fields(index,address,extent,&flags);
    *access=LOBYTE(flags);
}
/* Invalid CCPU vectors must break. The time slice hook never schedules. */
void EDL_fast_bop(ULONG code){(void)code;__debugbreak();}
BYTE *c_sas_touch(ULONG offset,ULONG length)
{ (void)offset;(void)length;__debugbreak();__assume(0); }
ULONG c_VirtualiseInstruction(ULONG pc,unsigned op,ULONG src,ULONG dst)
{ (void)pc;(void)op;(void)src;(void)dst;__debugbreak();__assume(0); }
void ActivityCheckAfterTimeSlice(void){}
