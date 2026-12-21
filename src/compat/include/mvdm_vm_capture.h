#pragma once
#include "mvdm_command_native_child.h"
#include "mvdm_command_launch.h"
#include "mvdm_vm_application.h"
DWORD mvdm_vm_command_snapshot(uint32_t,uint32_t,mvdm_command_capture **,ntvdm_vm_text **);
DWORD ntvdm_command_launch_prepare_guest(const mvdm_command_capture_view *,const HANDLE[3],ntvdm_command_launch **);
