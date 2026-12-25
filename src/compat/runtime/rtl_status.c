#define WIN32_NO_STATUS
#include "opennt_support_thread_interface.h"
#undef WIN32_NO_STATUS
#include <ntstatus.h>
NTSYSAPI ULONG NTAPI RtlNtStatusToDosErrorNoTeb(NTSTATUS);

/* ADAPTER-WIN32-057. Only XP's guest TEB observes this conversion. */
ULONG NTAPI RtlNtStatusToDosError(NTSTATUS input)
{
    ULONG id=(ULONG)input & ~FACILITY_NT_BIT;
    opennt_support_current_teb()->LastStatusValue=input;
    if(id==(ULONG)STATUS_NO_SUCH_DEVICE)return ERROR_FILE_NOT_FOUND;
    if(id==(ULONG)STATUS_LPC_REPLY_LOST)return ERROR_INTERNAL_ERROR;
    if(id==(ULONG)STATUS_OBJECTID_EXISTS || id==(ULONG)STATUS_DUPLICATE_OBJECTID)return id;
    return RtlNtStatusToDosErrorNoTeb(input);
}
