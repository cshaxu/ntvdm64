/* Finite routing below the retained BaseSrv owners. Mapping evidence:
 * OpenNT base/win32/server/srvinit.c BaseServerApiDispatchTable.
 * The full CSR dispatcher and non-VDM Base APIs are excluded. No command,
 * capacity, queue or retry policy is implemented here. */
#include "basesrv.h"
#include <base_dispatch.h>

/* The broker has already decoded the operation. Only the message layout
 * and handler belong to the original server. */
NTSTATUS OpenNtBaseDispatchOperation(PCSR_API_MSG message, uint32_t operation, ULONG length)
{
    PCSR_THREAD caller;
    PCSR_API_ROUTINE routine;
    ULONG expected;
    CSR_REPLY_STATUS reply = 0;
    if (!message) return STATUS_INVALID_PARAMETER;
#define VDM_ROUTE(op, handler, type) \
    case op: routine = handler; expected = sizeof(type); break
    switch (operation) {
    VDM_ROUTE(BROKER_VDM_CHECK, BaseSrvCheckVDM, BASE_CHECKVDM_MSG);
    VDM_ROUTE(BROKER_VDM_UPDATE, BaseSrvUpdateVDMEntry, BASE_UPDATE_VDM_ENTRY_MSG);
    VDM_ROUTE(BROKER_VDM_GET_NEXT, BaseSrvGetNextVDMCommand, BASE_GET_NEXT_VDM_COMMAND_MSG);
    VDM_ROUTE(BROKER_VDM_EXIT, BaseSrvExitVDM, BASE_EXIT_VDM_MSG);
    VDM_ROUTE(BROKER_VDM_IS_FIRST, BaseSrvIsFirstVDM, BASE_IS_FIRST_VDM_MSG);
    VDM_ROUTE(BROKER_VDM_EXIT_CODE, BaseSrvGetVDMExitCode, BASE_GET_VDM_EXIT_CODE_MSG);
    VDM_ROUTE(BROKER_VDM_REENTER, BaseSrvSetReenterCount, BASE_SET_REENTER_COUNT_MSG);
    VDM_ROUTE(BROKER_VDM_SET_DIRECTORIES, BaseSrvSetVDMCurDirs, BASE_GET_SET_VDM_CUR_DIRS_MSG);
    VDM_ROUTE(BROKER_VDM_GET_DIRECTORIES, BaseSrvGetVDMCurDirs, BASE_GET_SET_VDM_CUR_DIRS_MSG);
    VDM_ROUTE(BROKER_VDM_BAT, BaseSrvBatNotification, BASE_BAT_NOTIFICATION_MSG);
    VDM_ROUTE(BROKER_VDM_WOWEXEC, BaseSrvRegisterWowExec, BASE_REGISTER_WOWEXEC_MSG);
    default:
        message->ReturnValue = STATUS_INVALID_PARAMETER;
        return STATUS_INVALID_PARAMETER;
    }
#undef VDM_ROUTE
    caller = OpenNtBaseServerRequestThread();
    if (!caller || !caller->Process) {
        message->ReturnValue = STATUS_ACCESS_DENIED;
        return STATUS_ACCESS_DENIED;
    }
    if (length != expected) {
        message->ReturnValue = STATUS_INVALID_PARAMETER;
        return STATUS_INVALID_PARAMETER;
    }
    /* Never trust a caller identity carried in a decoded message. */
    message->h.ClientId = caller->ClientId;
    {
        const void *previous=OpenNtBaseBindServerRequestMessage(message);
        message->ReturnValue = routine(message, &reply);
        OpenNtBaseBindServerRequestMessage(previous);
    }
    return message->ReturnValue;
}
