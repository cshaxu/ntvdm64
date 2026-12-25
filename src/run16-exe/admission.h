#pragma once
#include "common/protocol/native_launch_type_interface.h"

typedef struct {
    PCWSTR command;
    BOOL wait;
    DWORD run16_id;
} run16_exe_launch_options;

int run16_exe_parse_launch_options(PCWSTR,run16_exe_launch_options *);
DWORD run16_exe_classify_native_launch_type(PCWSTR,DWORD *);
