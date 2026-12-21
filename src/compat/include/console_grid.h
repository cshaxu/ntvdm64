#pragma once
#include <windows.h>
typedef enum {
    GRID_RELATIVE, GRID_ABSOLUTE, /* native window, or buffer only */
    GRID_SHRINK,   /* shrink window only when necessary */
    GRID_VIEWPORT, /* bound the old window before copying viewport dimensions */
    GRID_FIT       /* fit window both before and after resizing storage */
} console_grid_mode;
BOOL opennt_console_resize_grid(HANDLE,const COORD *,console_grid_mode,const SMALL_RECT *);
