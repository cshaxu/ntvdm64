#pragma once
#include <windows.h>
#include "compat/console/native_console_diagnostics_interface.h"

typedef struct ntvwm_console_guard ntvwm_console_guard;
DWORD ntvwm_console_guard_start(HWND,ntvwm_console_guard **);
void ntvwm_console_guard_stop(ntvwm_console_guard *);
DWORD ntvwm_console_hide(HWND);
DWORD ntvwm_console_initialize(void);
BOOL ntvwm_console_quiescent(DWORD);
DWORD ntvwm_console_close(void);
DWORD ntvwm_input_write(HANDLE,const INPUT_RECORD *,DWORD,DWORD *);

/* Adopt transfers the buffer even on error. End releases a successful capture. */
#define NTVWM_TRANSFER_CELLS 4096u
typedef struct ntvwm_capture {
    HANDLE buffer;
    BOOL viewport;
    CONSOLE_SCREEN_BUFFER_INFOEX info;
    CONSOLE_CURSOR_INFO cursor;
} ntvwm_capture;
DWORD ntvwm_capture_begin(ntvwm_capture *);
DWORD ntvwm_capture_adopt(ntvwm_capture *,HANDLE);
void ntvwm_capture_end(ntvwm_capture *);
COORD ntvwm_cell_tile(DWORD,DWORD,DWORD,SMALL_RECT *);
DWORD ntvwm_capture_read(ntvwm_capture *,DWORD,CHAR_INFO *,DWORD,DWORD *);
DWORD ntvwm_screen_apply(HANDLE,const CONSOLE_SCREEN_BUFFER_INFOEX *,const CONSOLE_CURSOR_INFO *);
DWORD ntvwm_cells_write(HANDLE,DWORD,const CHAR_INFO *,DWORD);
