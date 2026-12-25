#pragma once
#include "console_endpoint_interface.h"
#include "../include/mvdm_softpc_mouse_bridge.h"
typedef enum { COMPAT_CONSOLE_ACTIVATION_OPEN, COMPAT_CONSOLE_ACTIVATION_CHECK_PAUSE, COMPAT_CONSOLE_ACTIVATION_CLOSE,
    COMPAT_CONSOLE_ACTIVATION_BIND_INPUT, COMPAT_CONSOLE_ACTIVATION_UNBIND_INPUT } compat_console_activation_operation;
typedef struct compat_console_activation {
    compat_console_endpoint *endpoint;
    mvdm_mouse_bridge *mouse;
    DWORD (*invoke)(void *,compat_console_activation_operation);
    void *context;
    HANDLE ready,released_pipe,released_peer,stop,failure_event;
    BOOL release_pending;
} compat_console_activation;
DWORD compat_console_activate(compat_console_activation *,BOOL);
