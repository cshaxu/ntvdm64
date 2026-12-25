#pragma once
#include "compat/vm/mvdm_vm_application_interface.h"
#include "ntvdm-exe/frontend/vm_frontend.h"
#include "ntvdm-exe/command/command_launch.h"
DWORD ntvdm_exe_mvdm_vm_command_execute(compat_vm_continuation *,compat_command_launch *,
    ntvdm_exe_vm_host *,const common_protocol_frontend_location *,DWORD *);
