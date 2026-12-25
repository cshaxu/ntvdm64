#pragma once
#include <windows.h>
#include "compat/console/console_io_interface.h"
#include "compat/console/console_video_buffer_interface.h"
#include "kvm/base/publisher_interface.h"

/* Only handoff owns full-buffer cells. A NULL snapshot borrows the cooked root. */
typedef struct {
    CHAR_INFO *cells;
    compat_console_io_state state;
    SMALL_RECT view;
    DWORD input_mode;
    BOOL deferred;
    UINT code_page;
    kvm_types_console_character_map map;
} ntcon_exe_frontend_grid;
