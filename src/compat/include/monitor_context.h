#pragma once
#include <windows.h>
struct _Vdm_Tib;
extern ULONG mvdm_monitor_ntvdm_state;
#undef pNtVDMState
#define pNtVDMState (&mvdm_monitor_ntvdm_state)
BOOL mvdm_monitor_bind_tib(struct _Vdm_Tib *);
int mvdm_monitor_bind_current_thread(void);
