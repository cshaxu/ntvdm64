#include <windows.h>
#include "compat/include/mvdm_softpc_wow_page_domain.h"

/* Task-lifecycle fixtures intentionally have no CCPU PMODE32 page domain.
 * They verify only that the original cleanup order retains and releases the
 * native task carrier.  The dedicated page-domain fixture verifies the
 * actual TEB +50h store and withdrawal. */
int __cdecl mvdm_softpc_wow_page_domain_set_expected_windows_version(
    unsigned long version)
{
    UNREFERENCED_PARAMETER(version);
    return 1;
}

int __cdecl mvdm_softpc_wow_page_domain_exchange_client_context(
    unsigned long *previous, unsigned long version, const unsigned long next[2])
{
    UNREFERENCED_PARAMETER(previous);
    UNREFERENCED_PARAMETER(version);
    UNREFERENCED_PARAMETER(next);
    /* This native-only fixture has no guest view. An accidental attempted
     * exchange must fail, never pretend that projection was exercised. */
    SetLastError(ERROR_INVALID_STATE);
    return 0;
}
