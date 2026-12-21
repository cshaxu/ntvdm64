#include "next_command.h"
#include "common/base_srv/base_rpc_client.h"

DWORD ntvwm_get_next_command(ntvwm_next_command *command)
{
    DWORD error;
    if(!command)return ERROR_INVALID_PARAMETER;
    ZeroMemory(command,sizeof(*command));
    error=OpenNtBaseClientGetNextNativeCommand(&command->start,&command->sender,
        &command->execution,&command->frontend,&command->request,&command->caller_generation);
    if(error)ntvwm_dispose_next_command(command);
    return error;
}

DWORD ntvwm_complete_next_command(DWORD request,DWORD exit_code)
{
    /* NTSRV uses request zero for a frontend I/O resume rather than a
     * Direct task. It still requires the authenticated completion RPC. */
    return OpenNtBaseClientCompleteNativeRequest(request,exit_code,0,0);
}

void ntvwm_dispose_next_command(ntvwm_next_command *command)
{
    if(!command)return;
    native_launch_free(&command->start);
    if(command->sender)CloseHandle(command->sender);
    if(command->execution)CloseHandle(command->execution);
    if(command->frontend)CloseHandle(command->frontend);
    ZeroMemory(command,sizeof(*command));
}
