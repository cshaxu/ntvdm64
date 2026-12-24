#pragma once
#include <windows.h>
#include "compat/include/console_io.h"
#include "compat/include/console_video_buffer.h"
#include "kvm/base/publisher_interface.h"

/* Only handoff owns full-buffer cells. A NULL snapshot borrows the cooked root. */
typedef struct {
    CHAR_INFO *cells;
    console_io_state state;
    SMALL_RECT view;
    DWORD input_mode;
    BOOL deferred;
    UINT code_page;
    kvm_types_console_character_map map;
} frontend_grid;
