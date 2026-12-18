/* DIVERGENCE(ADAPTER-WIN32-057): preserve the XP status contract of
 * NTVDM export 19 without writing the host TEB or shipping a conversion table. */
#define WIN32_NO_STATUS
#include "include/opennt_support_thread.h"
#undef WIN32_NO_STATUS
#include <ntstatus.h>

NTSYSAPI ULONG NTAPI RtlNtStatusToDosErrorNoTeb(NTSTATUS status);

ULONG NTAPI RtlNtStatusToDosError(NTSTATUS status)
{
    opennt_support_current_teb()->LastStatusValue = status;

    /* Match the four XP exceptions and their HRESULT_FROM_NT aliases.
     * Leave every other input, including customer codes, to NTDLL. */
    switch (status & ~FACILITY_NT_BIT) {
    case STATUS_NO_SUCH_DEVICE:
        return ERROR_FILE_NOT_FOUND;
    case STATUS_DUPLICATE_OBJECTID:
    case STATUS_OBJECTID_EXISTS:
        return (ULONG)(status & ~FACILITY_NT_BIT);
    case STATUS_LPC_REPLY_LOST:
        return ERROR_INTERNAL_ERROR;
    default:
        return RtlNtStatusToDosErrorNoTeb(status);
    }
}
