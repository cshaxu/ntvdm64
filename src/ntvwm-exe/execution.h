#pragma once
#include "next_command.h"

typedef struct ntvwm_exe_native_membership ntvwm_exe_carrier_t;
typedef struct ntvwm_exe_executions {
    ntvwm_exe_carrier_t *carrier;
    HANDLE stop,idle;
    CRITICAL_SECTION lock;
    SRWLOCK completion;
    DWORD active;
    LONG failure;
} ntvwm_exe_executions;

DWORD ntvwm_exe_begin_io(ntvwm_exe_carrier_t *,HANDLE);
void ntvwm_exe_release_launch(ntvwm_exe_carrier_t *);
DWORD ntvwm_exe_resume_io(ntvwm_exe_carrier_t *,HANDLE);
DWORD ntvwm_exe_end_io(ntvwm_exe_carrier_t *,DWORD,BOOL);
void ntvwm_exe_worker_fault(ntvwm_exe_carrier_t *,DWORD);

DWORD ntvwm_exe_executions_open(ntvwm_exe_executions *,ntvwm_exe_carrier_t *);
DWORD ntvwm_exe_execution_start(ntvwm_exe_executions *,ntvwm_exe_next_command *,DWORD);
DWORD ntvwm_exe_executions_wait_idle(ntvwm_exe_executions *);
void ntvwm_exe_executions_close(ntvwm_exe_executions *);
DWORD ntvwm_exe_launch_gui(ntvwm_exe_next_command *);
