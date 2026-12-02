#ifndef COMPAT_CONSOLE_ACTIVATION_H
#define COMPAT_CONSOLE_ACTIVATION_H

#include <windows.h>

struct compat_console_endpoint;
struct mvdm_mouse_bridge;

typedef enum compat_console_activation_operation {
    CONSOLE_ACTIVATION_OPEN,
    CONSOLE_ACTIVATION_CHECK_PAUSE,
    CONSOLE_ACTIVATION_CLOSE,
    CONSOLE_ACTIVATION_BIND_INPUT,
    CONSOLE_ACTIVATION_UNBIND_INPUT
} compat_console_activation_operation;

/* The endpoint lock protects borrowed handles. The synchronous provider and
 * its context remain bound for the owning console client lifetime. */
typedef struct compat_console_activation {
    struct compat_console_endpoint *endpoint;
    struct mvdm_mouse_bridge *mouse;
    HANDLE ready, stop, failure_event;
    DWORD (*invoke)(void *,compat_console_activation_operation);
    void *context;
    HANDLE released_pipe, released_peer;
    BOOL release_pending;
} compat_console_activation;

DWORD compat_console_activate(compat_console_activation *, BOOL active);
BOOL ntvdm_console_set_active(BOOL active);

#endif
