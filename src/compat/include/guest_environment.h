#pragma once
#include <windows.h>
DWORD common_guest_environment_root(PCSTR,DWORD,PCSTR,PSTR *,DWORD *);
int mvdm_softpc_project_wow_initial_environment(char **,WORD *,WORD);
