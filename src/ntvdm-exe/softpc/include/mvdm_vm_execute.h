#ifndef MVDM_VM_EXECUTE_H
#define MVDM_VM_EXECUTE_H
#include "compat/include/mvdm_vm_application.h"
#include "ntvdm-exe/command/include/command_launch.h"
#include "ntvdm-exe/frontend/vm_frontend.h"

/* Off-CPU executor only. All inputs remain owned by the caller until return;
 * frontend providers must remain alive throughout, including retirement.
 * Run16 reports NTSRV's terminal result. The executor retires the
 * frontend through NTSRV after any return, including invalidation.
 * The caller completes/releases the continuation and destroys launch data. */
DWORD mvdm_vm_command_execute(mvdm_vm_continuation *, ntvdm_command_launch *,
    ntvdm_vm_host *, const common_frontend_location *, DWORD *exit_code);
#endif
