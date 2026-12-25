#pragma once
#include "mvdm_command_launch_interface.h"
struct compat_command_launch {
    char *command,*environment,*directory;
    HANDLE streams[3];
    unsigned service;
    DWORD console_mask;
    LONG started;
};
