#pragma once
#include <windows.h>
typedef struct compat_command_launch compat_command_launch;
void compat_command_launch_destroy(compat_command_launch *);
DWORD compat_command_launch_prepare(unsigned,const char *,const char *,size_t,const char *,const HANDLE[3],compat_command_launch **);
