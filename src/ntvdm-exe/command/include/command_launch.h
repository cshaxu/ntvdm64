#pragma once
#include <windows.h>
#include "compat/include/mvdm_command_launch.h"
struct compat_command_child_request;
BOOL ntvdm_command_initialize(void);
void ntvdm_command_start_original(void *,struct compat_command_child_request *);
DWORD ntvdm_command_launch_start(ntvdm_command_launch *,HANDLE,HANDLE,DWORD,PROCESS_INFORMATION *);
