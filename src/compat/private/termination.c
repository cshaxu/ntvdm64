#include <windows.h>
#include "compat/include/host_context.h"
#include "compat/include/mvdm_softpc_termination.h"
static void (*close_host)(void);

int mvdm_softpc_termination_bind(void (*close_fn)(void))
{
    if (!close_fn) { SetLastError(ERROR_INVALID_PARAMETER); return 0; }
    if (close_host && close_host!=close_fn) { SetLastError(ERROR_ALREADY_INITIALIZED); return 0; }
    close_host=close_fn;
    return 1;
}
int mvdm_softpc_terminate_current_session(uint32_t close_first,uint32_t result)
{
    if (!compat_host_context_active(compat_host_context_current())) return 0;
    if (close_first && close_host) close_host();
    return compat_host_escape_terminate_current(result);
}
void ClearInstanceDataMarking(void)
{
    if (close_host) close_host();
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    compat_host_escape_terminate_current(ERROR_CALL_NOT_IMPLEMENTED);
}
