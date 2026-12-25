#pragma once
#include "ntvdm-exe/session/session.h"
#include "compat/console/console_file_interface.h"
#include "compat/console/console_video_interface.h"
#include "compat/include/console_graphics.h"
#include "compat/console/console_services_interface.h"
DWORD ntvdm_exe_console_client_begin(ntvdm_exe_session *);
void ntvdm_exe_console_client_end(ntvdm_exe_session *);
BOOL ntvdm_exe_console_inherit_launch_capabilities(ntvdm_exe_session *, HANDLE *, HANDLE *);
BOOL WINAPI GetConsoleKeyboardLayoutNameA(LPSTR);
