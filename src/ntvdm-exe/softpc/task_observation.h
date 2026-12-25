#pragma once
#include <windows.h>
#include "common/protocol/vdm_protocol_interface.h"

#define NTVDM_EXE_WORKER_OBSERVATION_CAPACITY 128u
typedef struct {
    SRWLOCK lock;
    HANDLE stop, wake, drained, thread;
    common_dos_observation fifo[NTVDM_EXE_WORKER_OBSERVATION_CAPACITY];
    unsigned read, write;
    LONG gap;
} ntvdm_exe_worker_task_observer;

DWORD ntvdm_exe_worker_task_observer_start(ntvdm_exe_worker_task_observer *);
BOOL ntvdm_exe_worker_task_observer_offer(ntvdm_exe_worker_task_observer *, const common_dos_observation *);
DWORD ntvdm_exe_worker_task_observer_drain(ntvdm_exe_worker_task_observer *);
void ntvdm_exe_worker_task_observer_stop(ntvdm_exe_worker_task_observer *);
