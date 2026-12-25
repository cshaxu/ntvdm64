#pragma once
#include <windows.h>
#include "compat/command/mvdm_command_launch_interface.h"
struct compat_command_child_request;
BOOL ntvdm_exe_command_initialize(void);
void ntvdm_exe_command_start_original(void *,struct compat_command_child_request *);
DWORD ntvdm_exe_command_launch_start(compat_command_launch *,HANDLE,HANDLE,DWORD,PROCESS_INFORMATION *);
