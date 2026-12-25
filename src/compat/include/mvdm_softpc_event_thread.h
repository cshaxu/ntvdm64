#pragma once
#include <windows.h>
typedef struct { HANDLE server,worker_close,console_close; } compat_worker_terminal_events;
extern compat_worker_terminal_events compat_worker_input_terminal_events;
BOOL mvdm_softpc_event_thread_alert_and_join(void);
BOOL mvdm_softpc_event_thread_resume(HANDLE);
BOOL ntvdm_worker_lifecycle_input_terminal(void);
DWORD mvdm_softpc_request_console_exit(void);
