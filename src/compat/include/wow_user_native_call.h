#pragma once
#include "wow_user_session_binding.h"
#include "wow_user_failure.h"
typedef struct wow_user_native_call {
    HWND target_window,returned_window;
    wow_user_runtime_thread *thread;
    BOOL held;
    struct wow_user_native_call *previous;
} wow_user_native_call;
BOOL WINAPI wow_user_native_call_begin(wow_user_native_call *,HWND);
BOOL WINAPI wow_user_native_call_end(wow_user_native_call *);
BOOL WINAPI wow_user_native_call_end_no_publication(wow_user_native_call *);
