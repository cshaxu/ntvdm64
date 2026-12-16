#include "include/mvdm_softpc_termination.h"
#include "immutable_binding.h"

#include "include/host_context.h"
#include <windows.h>

/* Direct standalone termination closes the initialized original host before
 * longjmp bypasses its normal host_main -> host_applClose tail. */
static void (*close_original_host)(void);

int mvdm_softpc_termination_bind(void (*close_host)(void))
{
    return compat_bind_once((PVOID volatile *)&close_original_host, (PVOID)close_host);
}

int mvdm_softpc_terminate_current_session(uint32_t vdm_for_wow,
    uint32_t completion_code)
{
    (void)vdm_for_wow;
    /* Restore the original host close cohort before the standalone escape.
     * In NT4 this escape was ExitProcess; in this process it is longjmp, so
     * an outer application entry cannot be the cleanup owner. */
    if (!close_original_host) RaiseFailFastException(NULL,NULL,0);
    close_original_host();
    return compat_host_escape_terminate_current(completion_code);
}

/* ADAPTER-SOFTPC-034: this profile has no VDD instance-data provider. */
void ClearInstanceDataMarking(void)
{
    (void)mvdm_softpc_terminate_current_session(0u, ERROR_CALL_NOT_IMPLEMENTED);
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
}
