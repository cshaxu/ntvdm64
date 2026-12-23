#include <windows.h>
#include "compat/include/mvdm_softpc_ccpu_wait.h"
static HANDLE pending;
int mvdm_softpc_ccpu_wait_begin(void)
{
    if(!pending)pending=CreateEventW(NULL,FALSE,FALSE,NULL);
    return pending!=NULL;
}
void mvdm_softpc_ccpu_wait_end(void)
{
    HANDLE event=pending;
    pending=NULL;
    if(event)CloseHandle(event);
}
void mvdm_softpc_ccpu_wait_signal(void){if(pending)SetEvent(pending);}
void mvdm_softpc_ccpu_wait_for_event(void){if(pending)WaitForSingleObject(pending,INFINITE);}
