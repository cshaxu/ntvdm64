#include <nt.h>
#include <basemsg.h>
#include <vdmapi.h>
#include "compat/include/base_transport.h"

BOOL WINAPI SetVDMCurrentDirectories(ULONG count,PCHAR block)
{
    /* The transport has no operation for publishing exit directories. */
    DWORD error=ERROR_INVALID_PARAMETER;
    if(block && count>=2 && !block[count-2] && !block[count-1]){
        const ntvdm_base_transport *client;
        LONG status=ntvdm_base_client(&client);
        if(!NT_SUCCESS(status))error=RtlNtStatusToDosError(status);
    }
    SetLastError(error);
    return FALSE;
}
