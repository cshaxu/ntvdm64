#include "../xp-abi/nt.h"
#include "../xp-abi/basemsg.h"
#include "../xp-abi/vdmapi.h"
#include "compat/base/base_transport_interface.h"

BOOL WINAPI SetVDMCurrentDirectories(ULONG count,PCHAR block)
{
    /* The transport has no operation for publishing exit directories. */
    DWORD error=ERROR_INVALID_PARAMETER;
    if(block && count>=2 && !block[count-2] && !block[count-1]){
        const compat_base_transport *client;
        LONG status=compat_base_client(&client);
        if(!NT_SUCCESS(status))error=RtlNtStatusToDosError(status);
    }
    SetLastError(error);
    return FALSE;
}
