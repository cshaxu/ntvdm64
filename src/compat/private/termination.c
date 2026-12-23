#include <windows.h>
#include "compat/include/host_context.h"
#include "compat/include/mvdm_softpc_termination.h"

static void (*shutdown_host)(void);
int mvdm_softpc_termination_bind(void (*proc)(void))
{
    if(proc && (!shutdown_host || proc==shutdown_host)){
        shutdown_host=proc;
        return 1;
    }
    SetLastError(proc?ERROR_ALREADY_INITIALIZED:ERROR_INVALID_PARAMETER);
    return 0;
}
int mvdm_softpc_terminate_current_session(uint32_t stop,uint32_t status)
{
    if(!compat_host_context_active(compat_host_context_current()))return 0;
    if(shutdown_host && stop)shutdown_host();
    return compat_host_escape_terminate_current(status);
}
void ClearInstanceDataMarking(void)
{
    if(shutdown_host)shutdown_host();
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    compat_host_escape_terminate_current(ERROR_CALL_NOT_IMPLEMENTED);
}
