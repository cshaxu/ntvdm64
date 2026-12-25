#pragma once
#include <windows.h>
#include "compat/console/console_io_interface.h"
typedef struct ntvwm_exe_presentation ntvwm_exe_presentation;
DWORD ntvwm_exe_presentation_open(HANDLE,HANDLE,HANDLE,DWORD,ntvwm_exe_presentation **);
void ntvwm_exe_presentation_close(ntvwm_exe_presentation *);
DWORD ntvwm_exe_presentation_begin(ntvwm_exe_presentation *,HANDLE);
DWORD ntvwm_exe_presentation_input(ntvwm_exe_presentation *,HANDLE,DWORD *);
DWORD ntvwm_exe_presentation_capture(ntvwm_exe_presentation *);
DWORD ntvwm_exe_presentation_flush(ntvwm_exe_presentation *);
DWORD ntvwm_exe_presentation_end(ntvwm_exe_presentation *);
