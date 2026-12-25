#pragma once
#include "ntvdm-exe/session/session.h"
#include "compat/console/console_file_interface.h"
#include "compat/console/console_video_interface.h"
#include "compat/include/console_graphics.h"
#include "compat/console/console_services_interface.h"
DWORD ntvdm_console_client_begin(session *);
void ntvdm_console_client_end(session *);
BOOL ntvdm_console_inherit_launch_capabilities(session *, HANDLE *, HANDLE *);
BOOL WINAPI GetConsoleKeyboardLayoutNameA(LPSTR);
