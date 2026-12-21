#pragma once
#include "mvdm_vm_application.h"
#include "mvdm_command_launch.h"
typedef DWORD (*mvdm_vm_command_submit)(void *,uint32_t,ntvdm_command_launch *,ntvdm_vm_text *,uint64_t *);
void mvdm_vm_command_bind(mvdm_vm_command_submit,void *);
DWORD mvdm_vm_command_admit(uint32_t,uint32_t,uint32_t,uint64_t *);
