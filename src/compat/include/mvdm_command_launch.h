#pragma once
#include <windows.h>
typedef struct ntvdm_command_launch ntvdm_command_launch;
void ntvdm_command_launch_destroy(ntvdm_command_launch *);
DWORD ntvdm_command_launch_prepare(unsigned,const char *,const char *,size_t,const char *,const HANDLE[3],ntvdm_command_launch **);
