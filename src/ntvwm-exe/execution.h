#pragma once
#include "next_command.h"

typedef struct native_membership Carrier;
typedef struct ntvwm_executions {
    Carrier *carrier;
    HANDLE stop,idle;
    CRITICAL_SECTION lock;
    SRWLOCK completion;
    DWORD active;
    LONG failure;
} ntvwm_executions;

DWORD begin_io(Carrier *,HANDLE);
void release_launch(Carrier *);
DWORD resume_io(Carrier *,HANDLE);
DWORD end_io(Carrier *,DWORD);
void worker_fault(Carrier *,DWORD);

DWORD ntvwm_executions_open(ntvwm_executions *,Carrier *);
DWORD ntvwm_execution_start(ntvwm_executions *,ntvwm_next_command *,DWORD);
DWORD ntvwm_executions_wait_idle(ntvwm_executions *);
void ntvwm_executions_close(ntvwm_executions *);
DWORD launch_gui(ntvwm_next_command *);
