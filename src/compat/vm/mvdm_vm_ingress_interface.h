#pragma once
#include "mvdm_vm_application_interface.h"
#include "../command/mvdm_command_launch_interface.h"
typedef DWORD (*compat_vm_command_submit)(void *,uint32_t,compat_command_launch *,compat_vm_text *,uint64_t *);
void compat_vm_command_bind(compat_vm_command_submit,void *);
DWORD compat_vm_command_admit(uint32_t,uint32_t,uint32_t,uint64_t *);
