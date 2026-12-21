#pragma once
#include <windows.h>
typedef struct {
    DWORD (*request_close)(void);
    DWORD (*authorize)(DWORD);
    DWORD (*close_frontends)(void);
    DWORD (*wow_startup)(ULONG,USHORT,BOOL);
} mvdm_worker_hooks;
void mvdm_softpc_bind_control(const mvdm_worker_hooks *);
DWORD mvdm_softpc_wait_terminal(DWORD wait);
extern struct mvdm_vm_rundown *mvdm_softpc_exit_rundown;
void ntvdm_worker_lifecycle_authorize_exit(void);
