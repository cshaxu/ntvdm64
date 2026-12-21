#pragma once
#include "mvdm_command_launch.h"
struct ntvdm_command_launch {
    char *command,*environment,*directory;
    HANDLE streams[3];
    unsigned service;
    DWORD console_mask;
    LONG started;
};
