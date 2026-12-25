#pragma once
#include "mvdm_vm_execute.h"
#include "compat/vm/mvdm_vm_io_interface.h"
typedef compat_vm_rundown ntvdm_exe_mvdm_vm_executor;
DWORD ntvdm_exe_mvdm_vm_executor_create(ntvdm_exe_mvdm_vm_executor **);
void ntvdm_exe_mvdm_vm_executor_destroy(ntvdm_exe_mvdm_vm_executor *);
DWORD ntvdm_exe_mvdm_vm_executor_submit(void *,uint32_t,compat_command_launch *,compat_vm_text *,uint64_t *);
static inline compat_vm_rundown *ntvdm_exe_mvdm_vm_executor_rundown(ntvdm_exe_mvdm_vm_executor *q){return q;}
