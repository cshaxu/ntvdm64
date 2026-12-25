#pragma once
#include "common/codec/native_launch_interface.h"

/* The validated RPC fields remain borrowed, including the writable command. */
DWORD ntvwm_exe_native_launch_start_suspended(const VDM_NATIVE *,HANDLE sender,
    HANDLE frontend,HANDLE execution,PROCESS_INFORMATION *);
