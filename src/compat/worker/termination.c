#include <windows.h>
#include "compat/include/host_context.h"
#include "compat/include/mvdm_softpc_termination.h"

static void (*compat_worker_shutdown_host)(void);
int compat_worker_termination_bind(void (*proc)(void))
{
    if(proc && (!compat_worker_shutdown_host || proc==compat_worker_shutdown_host)){
        compat_worker_shutdown_host=proc;
        return 1;
    }
    SetLastError(proc?ERROR_ALREADY_INITIALIZED:ERROR_INVALID_PARAMETER);
    return 0;
}
int mvdm_softpc_terminate_current_session(uint32_t stop,uint32_t status)
{
    if(!compat_host_context_active(compat_host_context_current()))return 0;
    if(compat_worker_shutdown_host && stop)compat_worker_shutdown_host();
    return compat_worker_host_escape_terminate_current(status);
}
void ClearInstanceDataMarking(void)
{
    if(compat_worker_shutdown_host)compat_worker_shutdown_host();
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    compat_worker_host_escape_terminate_current(ERROR_CALL_NOT_IMPLEMENTED);
}
