#pragma once
#include <windows.h>
#include "compat/include/console_io.h"
#include "compat/include/console_video_buffer.h"
#include "kvm/base/publisher_interface.h"

/* A compact VGA frame supersedes page until a Win32 consumer needs cells. */
typedef struct {
    HANDLE page, spare, candidate;
    BOOL deferred;
    SMALL_RECT view, pending;
    SHORT first, last;
    DWORD input_mode;
    int pointer;
    UINT code_page;
    kvm_console_character_map map;
} frontend_grid;
