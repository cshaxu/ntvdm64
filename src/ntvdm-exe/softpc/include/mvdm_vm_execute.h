#pragma once
#include "compat/include/mvdm_vm_application.h"
#include "ntvdm-exe/frontend/vm_frontend.h"
#include "ntvdm-exe/command/include/command_launch.h"
DWORD mvdm_vm_command_execute(mvdm_vm_continuation *,ntvdm_command_launch *,
    ntvdm_vm_host *,const common_frontend_location *,DWORD *);
