#pragma once
#include <windows.h>
#include "common/protocol/vdm_protocol.h"
#define NATIVE_LAUNCH_MAX_BYTES (1024u * 1024u)
typedef enum OPENNT_BASE_NATIVE_REQUEST_OPERATION {
    OPENNT_BASE_NATIVE_REQUEST_LAUNCH = 1, OPENNT_BASE_NATIVE_REQUEST_PARENT_RESUME
} OPENNT_BASE_NATIVE_REQUEST_OPERATION;
typedef struct run16_native_start {
    PCWSTR application, command, directory, environment;
    HANDLE standard[3], capabilities[2];
    DWORD console_mask;
} run16_native_start;
/* Only RPC outputs and queue copies own their fields. */
DWORD native_launch_view(VDM_NATIVE *, const run16_native_start *);
DWORD native_launch_copy(VDM_NATIVE *, const VDM_NATIVE *);
DWORD native_launch_validate(const VDM_NATIVE *);
void native_launch_free(VDM_NATIVE *);
