#include <nt.h>
#include <ntrtl.h>
#include "compat/include/mvdm_softpc_event_thread.h"

/* The event manager closes its public handle before unbinding its thread. */
static SRWLOCK admission=SRWLOCK_INIT;
static HANDLE manager;
static BOOL closed;

BOOL mvdm_softpc_event_thread_resume(HANDLE thread)
{
    HANDLE process=GetCurrentProcess(),ref=NULL;
    DWORD error=ERROR_SUCCESS;
    AcquireSRWLockExclusive(&admission);
    if (closed) error=ERROR_OPERATION_ABORTED;
    else if (manager) error=ERROR_ALREADY_EXISTS;
    else if (!DuplicateHandle(process,thread,process,&ref,0,FALSE,DUPLICATE_SAME_ACCESS))
        error=GetLastError();
    else if (ResumeThread(ref)==(DWORD)-1) {
        error=GetLastError();
        CloseHandle(ref);
    } else manager=ref;
    ReleaseSRWLockExclusive(&admission);
    if (error) SetLastError(error);
    return !error;
}

BOOL mvdm_softpc_event_thread_alert_and_join(void)
{
    BOOL ok=TRUE;
    AcquireSRWLockExclusive(&admission);
    closed=TRUE;
    if (manager) {
        if (WaitForSingleObject(manager,0)==WAIT_TIMEOUT)
            ok=NtAlertThread(manager)>=0;
        if (ok && WaitForSingleObject(manager,INFINITE)==WAIT_OBJECT_0) {
            CloseHandle(manager);
            manager=NULL;
        } else ok=FALSE;
    }
    ReleaseSRWLockExclusive(&admission);
    return ok;
}
