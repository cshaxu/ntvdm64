#pragma once
#include <windows.h>
struct _Vdm_Tib;
extern ULONG compat_worker_monitor_ntvdm_state;
#undef pNtVDMState
#define pNtVDMState (&compat_worker_monitor_ntvdm_state)
BOOL compat_worker_monitor_bind_tib(struct _Vdm_Tib *);
int compat_worker_monitor_bind_current_thread(void);
