#pragma once
#include <windows.h>
/* Zero attempts permits growth up to limit. Release successful snapshots once. */
DWORD lib_win32_process_observation_console_members_read(DWORD capacity,DWORD limit,DWORD attempts,DWORD **out_members,DWORD *out_count);
void lib_win32_process_observation_console_members_release(DWORD *members);
