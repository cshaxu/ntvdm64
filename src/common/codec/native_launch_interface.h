#pragma once
#include <windows.h>
#include "common/protocol/vdm_protocol_interface.h"
#define COMMON_CODEC_NATIVE_LAUNCH_MAX_BYTES (1024u * 1024u)
typedef enum common_codec_native_request_operation {
    COMMON_CODEC_NATIVE_REQUEST_LAUNCH = 1, COMMON_CODEC_NATIVE_REQUEST_PARENT_RESUME
} common_codec_native_request_operation;
typedef struct common_codec_run16_native_start {
    PCWSTR application, command, directory, environment;
    HANDLE standard[3], capabilities[2];
    DWORD console_mask;
} common_codec_run16_native_start;
/* Only RPC outputs and queue copies own their fields. */
DWORD common_codec_native_launch_view(VDM_NATIVE *, const common_codec_run16_native_start *);
DWORD common_codec_native_launch_copy(VDM_NATIVE *, const VDM_NATIVE *);
DWORD common_codec_native_launch_validate(const VDM_NATIVE *);
void common_codec_native_launch_free(VDM_NATIVE *);
