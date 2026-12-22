#include "basesrv.h"
#include <base_dispatch.h>

NTSTATUS OpenNtBaseDispatchOperation(PCSR_API_MSG message,PCSR_API_ROUTINE routine)
{
    CSR_REPLY_STATUS reply=0;
    PCSR_THREAD caller=OpenNtBaseServerRequestThread();
    if (!message || !routine) return STATUS_INVALID_PARAMETER;
    if (!caller || !caller->Process) return message->ReturnValue=STATUS_ACCESS_DENIED;
    message->h.ClientId=caller->ClientId;
    return message->ReturnValue=routine(message,&reply);
}
