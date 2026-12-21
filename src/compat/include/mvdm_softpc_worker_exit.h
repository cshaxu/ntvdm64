#pragma once
#include <windows.h>
typedef enum {
    MVDM_EXIT_CONSOLE_GROUP, MVDM_EXIT_PARTICIPANT, MVDM_EXIT_STATUS_ON_LOSS,
    MVDM_EXIT_STATUS, MVDM_EXIT_CLOSE_FRONTENDS, MVDM_EXIT_CONSOLE_CONTROL,
    MVDM_WOW_STARTED, MVDM_WOW_BIND
} mvdm_softpc_exit_operation;
typedef DWORD (*guest_control_fn)(void *,mvdm_softpc_exit_operation,ULONG,USHORT);
void mvdm_softpc_bind_control(guest_control_fn,void *);
extern volatile LONG mvdm_softpc_exit_owner;
extern BOOL mvdm_softpc_exit_original_ready;
extern struct mvdm_vm_rundown *mvdm_softpc_exit_rundown;
void ntvdm_worker_lifecycle_authorize_exit(void);
