#pragma once
#include "ntvdm-exe/session/session.h"
#include "compat/include/console_file.h"
#include "compat/include/console_video.h"
#include "compat/include/console_graphics.h"
#include "compat/include/console_services.h"
DWORD ntvdm_console_client_begin(session *);
void ntvdm_console_client_end(session *);
BOOL ntvdm_console_inherit_launch_capabilities(session *, HANDLE *, HANDLE *);
BOOL WINAPI GetConsoleKeyboardLayoutNameA(LPSTR);
