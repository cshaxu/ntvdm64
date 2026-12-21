#pragma once
#include <windows.h>
typedef struct {
    BYTE **state,**control,**status,**host_state;
    WORD *ports,*counts;
    HANDLE *handles;
    BYTE *modes,*buffers;
    WORD stride;
    BYTE no_simulation,simulate,direct,vdd;
} mvdm_monitor_printer_view;
typedef struct { void *tib; void (*printer_view)(mvdm_monitor_printer_view *); } mvdm_monitor_provider;
extern ULONG mvdm_monitor_ntvdm_state;
#undef pNtVDMState
#define pNtVDMState (&mvdm_monitor_ntvdm_state)
BOOL mvdm_monitor_bind_provider(const mvdm_monitor_provider *);
BOOL mvdm_monitor_get_printer(mvdm_monitor_printer_view *);
int mvdm_monitor_bind_current_thread(void);
