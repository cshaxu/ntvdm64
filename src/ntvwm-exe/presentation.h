#pragma once
#include <windows.h>
#include "compat/include/console_io.h"
typedef struct ntvwm_presentation ntvwm_presentation;
DWORD ntvwm_presentation_open(HANDLE,HANDLE,HANDLE,DWORD,ntvwm_presentation **);
void ntvwm_presentation_close(ntvwm_presentation *);
DWORD ntvwm_presentation_begin(ntvwm_presentation *,HANDLE);
DWORD ntvwm_presentation_input(ntvwm_presentation *,HANDLE,DWORD *);
DWORD ntvwm_presentation_capture(ntvwm_presentation *,const console_text_style *);
DWORD ntvwm_presentation_flush(ntvwm_presentation *,const console_text_style *);
DWORD ntvwm_presentation_end(ntvwm_presentation *,const console_text_style *);
