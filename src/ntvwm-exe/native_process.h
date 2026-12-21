#ifndef NTVWM_NATIVE_PROCESS_H
#define NTVWM_NATIVE_PROCESS_H
#include "common/codec/native_launch.h"

/* Bind the suspended target to its authenticated request before execution. */
DWORD ntvwm_native_launch_start_suspended(const run16_native_start *,DWORD,PROCESS_INFORMATION *);
#endif
