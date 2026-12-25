#include "../xp-abi/nt.h"
#include "../xp-abi/ntrtl.h"
#include "compat/include/mvdm_softpc_event_thread.h"
static SRWLOCK compat_worker_gate=SRWLOCK_INIT;
static HANDLE compat_worker_running;
static BOOL compat_worker_stopping;

BOOL mvdm_softpc_event_thread_resume(HANDLE source)
{
    HANDLE self=GetCurrentProcess(),copy;
    DWORD rc=0;
    AcquireSRWLockExclusive(&compat_worker_gate);
    if(compat_worker_stopping)rc=ERROR_OPERATION_ABORTED;
    else if(compat_worker_running)rc=ERROR_ALREADY_EXISTS;
    else if(!DuplicateHandle(self,source,self,&copy,0,FALSE,DUPLICATE_SAME_ACCESS))rc=GetLastError();
    else if(ResumeThread(copy)!=(DWORD)-1)compat_worker_running=copy;
    else{
        rc=GetLastError();
        CloseHandle(copy);
    }
    ReleaseSRWLockExclusive(&compat_worker_gate);
    if(rc)SetLastError(rc);
    return rc==0;
}
BOOL mvdm_softpc_event_thread_alert_and_join(void)
{
    AcquireSRWLockExclusive(&compat_worker_gate);
    compat_worker_stopping=TRUE;
    if(compat_worker_running && (WaitForSingleObject(compat_worker_running,0)!=WAIT_TIMEOUT || NtAlertThread(compat_worker_running)>=0)
        && WaitForSingleObject(compat_worker_running,INFINITE)==WAIT_OBJECT_0){
        CloseHandle(compat_worker_running);
        compat_worker_running=NULL;
    }
    BOOL done=compat_worker_running==NULL;
    ReleaseSRWLockExclusive(&compat_worker_gate);
    return done;
}
