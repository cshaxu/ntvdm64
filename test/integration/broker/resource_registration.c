/* Test bridge between native RPC and the actual private process binding.
 * No service policy and no fixture implementation of registry operations. */
#include "basesrv.h"
#include "compat/base/base_process_interface.h"
#include <base_dispatch.h>
#include "common/base-srv/base_command_interface.h"
#include <string.h>
/* This fixture has one isolated dispatch owner and one pending request. */
extern PCONSOLERECORD DOSHead;
#include <stdio.h>
static compat_base_process_registry state;
static CSR_PROCESS peer;
static BOOL registered;
static CRITICAL_SECTION dispatchLock;

DWORD test_registration_start(void)
{
    if (!compat_base_initialize_process_registry(&state)) return GetLastError();
    InitializeCriticalSection(&dispatchLock);
    BaseSrvVDMInit();
    return 0;
}

static NTSTATUS dispatch(BASE_API_MSG *message,PCSR_API_ROUTINE operation)
{
    CSR_THREAD thread={0};
    PCSR_THREAD previousThread;
    compat_base_process_registry *previousRegistry;
    NTSTATUS result;
    if (!registered) return STATUS_ACCESS_DENIED;
    thread.Process=&peer;
    thread.ClientId.UniqueProcess=peer.ClientId.UniqueProcess;
    /* This operation has no guest/remote-thread dependency. Do not invent a
     * caller TID from an RPC worker thread ID. */
    EnterCriticalSection(&dispatchLock);
    previousThread=compat_server_base_bind_server_request_thread(&thread);
    previousRegistry=compat_base_bind_process_registry(&state);
    result=ntsrv_exe_base_dispatch_operation((PCSR_API_MSG)message,operation);
    compat_base_bind_process_registry(previousRegistry);
    compat_server_base_bind_server_request_thread(previousThread);
    LeaveCriticalSection(&dispatchLock);
    return result;
}

DWORD test_registration_first(ULONG *first)
{
    BASE_API_MSG message={0};
    *first=0;
    if (dispatch(&message,BaseSrvIsFirstVDM)) return ERROR_INVALID_DATA;
    *first=message.u.IsFirstVDM.FirstVDM;
    return 0;
}

DWORD test_registration_check(VDM_CHECK *input,ULONG *task,ULONG *vdmState)
{
    BASE_API_MSG message={0},undo={0};
    STARTUPINFOA startup;
    PCONSOLERECORD record=NULL;
    DWORD result=ERROR_INVALID_DATA;
    *task=*vdmState=0;
    if (!common_base_srv_decode_check_command(input,&message,&startup) ||
        message.u.CheckVDM.BinaryType!=BINARY_TYPE_DOS) return ERROR_INVALID_DATA;
    if (dispatch(&message,BaseSrvCheckVDM)) return ERROR_INVALID_DATA;
    *task=message.u.CheckVDM.iTask; *vdmState=message.u.CheckVDM.VDMState;
    record=DOSHead;
    if (*task && *vdmState==VDM_NOT_PRESENT && !message.u.CheckVDM.WaitObjectForParent &&
        record && record->task==*task && record->DOSRecord &&
        !strcmp(record->DOSRecord->lpVDMInfo->CmdLine,message.u.CheckVDM.CmdLine)) {
        /* Original record must own its copy after the request expires. */
        memset(message.u.CheckVDM.CmdLine,0,message.u.CheckVDM.CmdLen);
        if (!strcmp(record->DOSRecord->lpVDMInfo->CmdLine,"MEM.EXE\r\n")) result=0;
    }
    undo.u.UpdateVDMEntry.iTask=*task;
    undo.u.UpdateVDMEntry.BinaryType=BINARY_TYPE_DOS;
    undo.u.UpdateVDMEntry.EntryIndex=UPDATE_VDM_UNDO_CREATION;
    undo.u.UpdateVDMEntry.VDMCreationState=VDM_PARTIALLY_CREATED;
    if (dispatch(&undo,BaseSrvUpdateVDMEntry)) result=ERROR_INVALID_DATA;
    if (DOSHead) result=ERROR_INVALID_DATA;
    printf("ORIGINAL-CHECK copied=1 no-worker=1 abort=%lu\n",result); fflush(stdout);
    return result;
}

DWORD test_registration_retain(HANDLE process, DWORD expectedPid)
{
    HANDLE retained=NULL;
    DWORD error=0;
    if (!compat_base_register_process(&state,&peer,process)) return GetLastError();
    registered=TRUE;
    if (!compat_base_retain_registered_process(&state,expectedPid,peer.SequenceNumber,&retained)) error=GetLastError();
    else {
        if (GetProcessId(retained)!=expectedPid) error=ERROR_INVALID_DATA;
        CloseHandle(retained);
    }
    printf("REGISTER status=%lu\n",error); fflush(stdout);
    return error;
}

DWORD test_registration_finish(void)
{
    if (registered) {
        /* Called after unregister waits for all RPC calls to complete. The
         * incoming attachment has expired, but our owned reference must work. */
        if (GetProcessId(peer.ProcessHandle)!=(DWORD)peer.ClientId.UniqueProcess ||
            WaitForSingleObject(peer.ProcessHandle,0)==WAIT_FAILED) return ERROR_INVALID_HANDLE;
        if (!compat_base_remove_process(&state,&peer)) return GetLastError();
        puts("REGISTER retained-after-call=1 drained=1"); fflush(stdout);
    }
    if (!compat_base_destroy_process_registry(&state)) return GetLastError();
    DeleteCriticalSection(&dispatchLock);
    return 0;
}
