#pragma once
#include "console_endpoint.h"
#include "mvdm_softpc_mouse_bridge.h"
typedef enum { CONSOLE_ACTIVATION_OPEN, CONSOLE_ACTIVATION_CHECK_PAUSE, CONSOLE_ACTIVATION_CLOSE,
    CONSOLE_ACTIVATION_BIND_INPUT, CONSOLE_ACTIVATION_UNBIND_INPUT } compat_console_activation_operation;
typedef struct compat_console_activation {
    compat_console_endpoint *endpoint;
    mvdm_mouse_bridge *mouse;
    DWORD (*invoke)(void *,compat_console_activation_operation);
    void *context;
    HANDLE ready,released_pipe,released_peer,stop,failure_event;
    BOOL release_pending;
} compat_console_activation;
DWORD compat_console_activate(compat_console_activation *,BOOL);
