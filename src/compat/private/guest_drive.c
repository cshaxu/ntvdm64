#include <nt.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <vdmapi.h>
#include "compat/include/base_transport.h"

BOOL WINAPI SetVDMCurrentDirectories(ULONG n,PCHAR paths)
{
    if(!paths||n<2||paths[n-1]||paths[n-2]){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    BASE_API_MSG packet={0};
    packet.u.GetSetVDMCurDirs.cchCurDirs=n;
    packet.u.GetSetVDMCurDirs.lpszzCurDirs=paths;
    LONG status=NtvdmBaseClientCallServer(&packet,NULL,
        CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepSetVDMCurDirs),sizeof(packet.u.GetSetVDMCurDirs));
    if(!NT_SUCCESS(status))SetLastError(RtlNtStatusToDosError(status));
    return NT_SUCCESS(status);
}
