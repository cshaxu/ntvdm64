#pragma once
#include <windows.h>
/* Commit an unpublished child, or consume its handles on startup failure. */
DWORD lib_win32_process_launch_commit(PROCESS_INFORMATION *,DWORD error,BOOL resume);
