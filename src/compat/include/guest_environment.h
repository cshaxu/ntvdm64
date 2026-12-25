#pragma once
#include <windows.h>
/* NULL root selects the current product short path. */
DWORD compat_guest_fs_common_guest_environment_root(PCSTR,DWORD,PCSTR,PSTR *,DWORD *);
int mvdm_softpc_project_wow_initial_environment(char **,WORD *,WORD);
