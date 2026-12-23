#pragma once
#include "compat/include/console_grid.h"
#include "compat/include/console_io.h"
#include "compat/include/console_video_buffer.h"
#include "kvm/base/publisher_interface.h"

typedef struct {
    HANDLE page, candidate, spare;
    SMALL_RECT view, pending, damage;
    DWORD revision, input_mode;
    console_text_configuration config;
    UINT code_page;
    kvm_console_character_map map;
    int pointer;
} frontend_grid;
