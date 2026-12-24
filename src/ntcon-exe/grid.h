#pragma once
#include <windows.h>
#include "compat/include/console_io.h"
#include "compat/include/console_video_buffer.h"
#include "kvm/base/publisher_interface.h"

/* Only handoff owns full-buffer cells. A NULL snapshot borrows the cooked root. */
typedef struct {
    CHAR_INFO *cells,*candidate;
    console_io_state state;
    SMALL_RECT view;
    COORD extent;
    DWORD received,input_mode;
    BOOL deferred,dos;
    UINT code_page;
    kvm_console_character_map map;
} frontend_grid;
