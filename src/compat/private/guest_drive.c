#include <nt.h>
#include <basemsg.h>
#include <vdmapi.h>
#include "compat/include/base_transport.h"

BOOL WINAPI SetVDMCurrentDirectories(ULONG n,PCHAR paths)
{
    if(!paths||n<2||paths[n-1]||paths[n-2]){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    /* There is no exit-directory channel. Each launch carries its caller's cwd. */
    const ntvdm_base_transport *t;
    LONG status=ntvdm_base_client(&t);
    SetLastError(NT_SUCCESS(status)?ERROR_INVALID_PARAMETER:RtlNtStatusToDosError(status));
    return FALSE;
}
