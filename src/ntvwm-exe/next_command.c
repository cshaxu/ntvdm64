#include "common/base-srv/base_rpc_client_interface.h"
#include "next_command.h"

DWORD ntvwm_exe_get_next_command(ntvwm_exe_next_command *out)
{
    *out=(ntvwm_exe_next_command){0};
    DWORD status=common_base_srv_client_get_next_native_command(&out->start,&out->sender,
        &out->execution,&out->frontend,&out->request,&out->caller_generation);
    if(status)ntvwm_exe_dispose_next_command(out);
    return status;
}

/* Resume (request zero) must still acknowledge the authenticated dispatch. */
DWORD ntvwm_exe_complete_next_command(DWORD id,DWORD result)
{
    return common_base_srv_client_complete_native_request(id,result,0,0);
}
