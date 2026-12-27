#pragma once
#include <windows.h>
typedef struct {
    DWORD (*request_close)(void);
    DWORD (*authorize)(DWORD);
    DWORD (*wow_startup)(ULONG,USHORT,BOOL);
} compat_worker_hooks;
void compat_worker_bind_control(const compat_worker_hooks *);
void compat_base_bind_dos_exit_status(const UINT *);
DWORD compat_worker_wait_terminal(DWORD wait);
extern struct compat_vm_rundown *compat_worker_exit_rundown;
void ntvdm_worker_lifecycle_authorize_exit(void);
