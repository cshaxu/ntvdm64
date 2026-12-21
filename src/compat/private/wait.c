#include <windows.h>
#include "compat/include/mvdm_softpc_ccpu_wait.h"

/* One CCPU per worker. F brackets producers and simulator with begin/end.
   Pending interrupts live in CCPU. An auto-reset event retains an early
   signal and coalesces duplicate wakes without resetting the interrupt map. */
static HANDLE wake;

int mvdm_softpc_ccpu_wait_begin(void)
{
    if (wake) return TRUE;
    wake=CreateEventW(NULL,FALSE,FALSE,NULL);
    return wake!=NULL;
}

void mvdm_softpc_ccpu_wait_end(void)
{
    if (wake) CloseHandle(wake);
    wake=NULL;
}

void mvdm_softpc_ccpu_wait_signal(void)
{
    if (wake) SetEvent(wake);
}

void mvdm_softpc_ccpu_wait_for_event(void)
{
    if (wake) WaitForSingleObject(wake,INFINITE);
}
