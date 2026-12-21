#pragma once
#include "connection.h"
#include <stdint.h>

/* Launcher only. The caller owns successful attachments. */
DWORD common_rpc_start_frontend(const common_rpc_connection *state,uint64_t window,BOOL borrowed,
    HANDLE *root,HANDLE *capability,HANDLE *restored);
DWORD common_rpc_wait_frontend_console_restored(const common_rpc_connection *state);
