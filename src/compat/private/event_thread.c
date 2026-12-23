#include <nt.h>
#include <ntrtl.h>
#include "compat/include/mvdm_softpc_event_thread.h"
static SRWLOCK gate=SRWLOCK_INIT;
static HANDLE running;
static BOOL stopping;

BOOL mvdm_softpc_event_thread_resume(HANDLE source)
{
    HANDLE self=GetCurrentProcess(),copy;
    DWORD rc=0;
    AcquireSRWLockExclusive(&gate);
    if(stopping)rc=ERROR_OPERATION_ABORTED;
    else if(running)rc=ERROR_ALREADY_EXISTS;
    else if(!DuplicateHandle(self,source,self,&copy,0,FALSE,DUPLICATE_SAME_ACCESS))rc=GetLastError();
    else if(ResumeThread(copy)!=(DWORD)-1)running=copy;
    else{
        rc=GetLastError();
        CloseHandle(copy);
    }
    ReleaseSRWLockExclusive(&gate);
    if(rc)SetLastError(rc);
    return rc==0;
}
BOOL mvdm_softpc_event_thread_alert_and_join(void)
{
    AcquireSRWLockExclusive(&gate);
    stopping=TRUE;
    if(running && (WaitForSingleObject(running,0)!=WAIT_TIMEOUT || NtAlertThread(running)>=0)
        && WaitForSingleObject(running,INFINITE)==WAIT_OBJECT_0){
        CloseHandle(running);
        running=NULL;
    }
    BOOL done=running==NULL;
    ReleaseSRWLockExclusive(&gate);
    return done;
}
