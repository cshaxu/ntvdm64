#include <windows.h>
#include "compat/include/mvdm_softpc_ccpu_wait.h"
static HANDLE compat_worker_pending;
int compat_worker_ccpu_wait_begin(void)
{
    if(!compat_worker_pending)compat_worker_pending=CreateEventW(NULL,FALSE,FALSE,NULL);
    return compat_worker_pending!=NULL;
}
void compat_worker_ccpu_wait_end(void)
{
    HANDLE event=compat_worker_pending;
    compat_worker_pending=NULL;
    if(event)CloseHandle(event);
}
void mvdm_softpc_ccpu_wait_signal(void){if(compat_worker_pending)SetEvent(compat_worker_pending);}
void mvdm_softpc_ccpu_wait_for_event(void){if(compat_worker_pending)WaitForSingleObject(compat_worker_pending,INFINITE);}
