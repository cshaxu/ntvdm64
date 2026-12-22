#include "common/base_srv/base_rpc_client.h"
#include "next_command.h"

DWORD ntvwm_get_next_command(ntvwm_next_command *out)
{
    *out=(ntvwm_next_command){0};
    DWORD status=OpenNtBaseClientGetNextNativeCommand(&out->start,&out->sender,
        &out->execution,&out->frontend,&out->request,&out->caller_generation);
    if(status)ntvwm_dispose_next_command(out);
    return status;
}

/* Resume (request zero) must still acknowledge the authenticated dispatch. */
DWORD ntvwm_complete_next_command(DWORD id,DWORD result)
{
    return OpenNtBaseClientCompleteNativeRequest(id,result,0,0);
}
