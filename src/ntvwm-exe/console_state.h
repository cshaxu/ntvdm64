#pragma once
#include <windows.h>
#include "compat/console/native_console_diagnostics_interface.h"

typedef struct ntvwm_exe_console_guard ntvwm_exe_console_guard;
DWORD ntvwm_exe_console_guard_start(HWND,ntvwm_exe_console_guard **);
void ntvwm_exe_console_guard_stop(ntvwm_exe_console_guard *);
DWORD ntvwm_exe_console_hide(HWND);
DWORD ntvwm_exe_console_initialize(void);
BOOL ntvwm_exe_console_quiescent(DWORD,BOOL *);
DWORD ntvwm_exe_console_close(void);
DWORD ntvwm_exe_input_write(HANDLE,const INPUT_RECORD *,DWORD,DWORD *);

/* Adopt transfers the buffer even on error. End releases a successful capture. */
#define NTVWM_EXE_TRANSFER_CELLS 4096u
typedef struct ntvwm_exe_capture {
    HANDLE buffer;
    BOOL viewport;
    CONSOLE_SCREEN_BUFFER_INFOEX info;
    CONSOLE_CURSOR_INFO cursor;
} ntvwm_exe_capture;
DWORD ntvwm_exe_capture_begin(ntvwm_exe_capture *);
DWORD ntvwm_exe_capture_adopt(ntvwm_exe_capture *,HANDLE);
void ntvwm_exe_capture_end(ntvwm_exe_capture *);
COORD ntvwm_exe_cell_tile(DWORD,DWORD,DWORD,SMALL_RECT *);
DWORD ntvwm_exe_capture_read(ntvwm_exe_capture *,DWORD,CHAR_INFO *,DWORD,DWORD *);
DWORD ntvwm_exe_screen_apply(HANDLE,const CONSOLE_SCREEN_BUFFER_INFOEX *,const CONSOLE_CURSOR_INFO *);
DWORD ntvwm_exe_cells_write(HANDLE,DWORD,const CHAR_INFO *,DWORD);
