#ifndef NTVWM_CONSOLE_STATE_H
#define NTVWM_CONSOLE_STATE_H
#include <windows.h>
#include "compat/include/native_console_diagnostics.h"

/* Backend-local lease. Only info/cursor/modes and bounded CHAR_INFO tiles cross
 * to the root presenter; the active-buffer HANDLE never crosses the wire. */
typedef struct ntvwm_capture {
    HANDLE buffer;
    CONSOLE_SCREEN_BUFFER_INFOEX info;
    CONSOLE_CURSOR_INFO cursor;
} ntvwm_capture;

DWORD ntvwm_capture_begin(ntvwm_capture *);
/* One-time invisible carrier setup, before targets exist. Fixed font metrics
 * keep ordinary native resize APIs independent of inherited host font size. */
DWORD ntvwm_console_initialize(void);
/* Exact borrowed carrier HWND only; no process/window discovery. Cosmetic
 * errors never replace execution results. Stop must precede Console detach. */
typedef struct ntvwm_console_guard ntvwm_console_guard;
DWORD ntvwm_console_guard_start(HWND,ntvwm_console_guard **);
void ntvwm_console_guard_stop(ntvwm_console_guard *);
DWORD ntvwm_console_hide(HWND);
/* Takes ownership of an open buffer, including on capture failure. */
DWORD ntvwm_capture_adopt(ntvwm_capture *,HANDLE);
COORD ntvwm_cell_tile(DWORD width,DWORD offset,DWORD capacity,SMALL_RECT *);
DWORD ntvwm_capture_read(ntvwm_capture *,DWORD offset,
    CHAR_INFO *,DWORD capacity,DWORD *count);
void ntvwm_capture_end(ntvwm_capture *);
/* Apply the acknowledged screen to this worker's invisible Console carrier.
 * Visible presentation and its bitmap font remain entirely NTCON-owned. */
DWORD ntvwm_screen_apply(HANDLE,const CONSOLE_SCREEN_BUFFER_INFOEX *,const CONSOLE_CURSOR_INFO *);
DWORD ntvwm_cells_write(HANDLE,DWORD,const CHAR_INFO *,DWORD);
/* One completion-boundary resource check, not a task census. The caller holds
 * the signalled direct target HANDLE, pinning completed_target against reuse.
 * Failure or any other live attachment prevents automatic CloseOnExit. */
BOOL ntvwm_console_quiescent(DWORD completed_target);
/* Explicit management shutdown only. Detach this carrier, request normal
 * Console close, and confirm the owned window disappeared before success. */
DWORD ntvwm_console_close(void);
/* UI-side control processing recovered from S8; the Console still owns line
 * editing and signal delivery. written counts accepted records, not consumption. */
DWORD ntvwm_input_write(HANDLE,const INPUT_RECORD *,DWORD count,DWORD *written);
#endif
