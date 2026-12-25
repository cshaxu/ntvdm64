#pragma once
#include "wow_user_failure_interface.h"
typedef struct compat_wow_user_native_call {
    struct compat_wow_user_runtime_thread *thread;
    BOOL held;
    struct compat_wow_user_native_call *previous;
} compat_wow_user_native_call;
BOOL WINAPI compat_wow_user_native_call_begin(compat_wow_user_native_call *);
BOOL WINAPI compat_wow_user_native_call_end(compat_wow_user_native_call *);
