#pragma once
#include "../command/mvdm_command_native_child_interface.h"
#include "../command/mvdm_command_launch_interface.h"
#include "mvdm_vm_application_interface.h"
DWORD compat_vm_command_snapshot(uint32_t,uint32_t,compat_command_capture **,compat_vm_text **);
DWORD compat_vm_command_launch_prepare_guest(const compat_command_capture_view *,const HANDLE[3],compat_command_launch **);
