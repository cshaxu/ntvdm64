#ifndef COMMON_NATIVE_LAUNCH_CODEC_H
#define COMMON_NATIVE_LAUNCH_CODEC_H
#include <windows.h>
#include <stdint.h>
#include "common/protocol/vdm_protocol.h"
/* Product packet bound, not a Windows environment-size restriction. Allow
 * long Unicode environments and all existing 32767-character string fields. */
#define NATIVE_LAUNCH_MAX_BYTES (1024u * 1024u)
typedef enum OPENNT_BASE_NATIVE_REQUEST_OPERATION {
    OPENNT_BASE_NATIVE_REQUEST_LAUNCH=1,
    OPENNT_BASE_NATIVE_REQUEST_PARENT_RESUME=2
} OPENNT_BASE_NATIVE_REQUEST_OPERATION;
typedef struct run16_native_start {
    PCWSTR application,command,directory,environment;
    HANDLE standard[3],capabilities[2];
    DWORD console_mask;
} run16_native_start;
/* View borrows input. Free only a queue copy or a received RPC result. */
DWORD native_launch_view(VDM_NATIVE *,const run16_native_start *);
DWORD native_launch_validate(const VDM_NATIVE *);
DWORD native_launch_copy(VDM_NATIVE *,const VDM_NATIVE *);
void native_launch_free(VDM_NATIVE *);
#endif
