#pragma once
#include <windows.h>
/* Zero attempts permits growth up to limit. Release successful snapshots once. */
DWORD common_console_members_read(DWORD capacity,DWORD limit,DWORD attempts,DWORD **members,DWORD *count);
void common_console_members_release(DWORD *members);
