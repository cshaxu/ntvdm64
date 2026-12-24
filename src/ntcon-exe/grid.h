#pragma once
#include "compat/include/console_grid.h"
#include "compat/include/console_io.h"
#include "compat/include/console_video_buffer.h"
#include "kvm/base/publisher_interface.h"

/* A compact VGA frame supersedes page until a Win32 consumer needs cells. */
typedef struct {
    HANDLE page, spare, candidate;
    BOOL deferred;
    SMALL_RECT view, pending;
    SHORT first, last;
    DWORD input_mode, revision;
    int pointer;
    UINT code_page;
    kvm_console_character_map map;
    console_text_configuration config;
} frontend_grid;
