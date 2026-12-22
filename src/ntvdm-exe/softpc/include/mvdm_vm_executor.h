#pragma once
#include "mvdm_vm_execute.h"
#include "compat/include/mvdm_vm_io.h"
typedef mvdm_vm_rundown mvdm_vm_executor;
DWORD mvdm_vm_executor_create(mvdm_vm_executor **);
void mvdm_vm_executor_destroy(mvdm_vm_executor *);
DWORD mvdm_vm_executor_submit(void *,uint32_t,ntvdm_command_launch *,ntvdm_vm_text *,uint64_t *);
static inline mvdm_vm_rundown *mvdm_vm_executor_rundown(mvdm_vm_executor *q){return q;}
