#pragma once
#include "task_observation.h"
#include "ntvdm-exe/session/session.h"

typedef struct {
    uint64_t occurrence, direct;
    USHORT psp;
} ntvdm_exe_dos_occurrence;
typedef struct {
    ntvdm_exe_worker_task_observer outbox;
    ntvdm_exe_session *owner;
    DWORD cpu;
    uint64_t serial;
    ntvdm_exe_dos_occurrence slots[256];
} ntvdm_exe_dos_observer;
DWORD ntvdm_exe_dos_observer_start(ntvdm_exe_dos_observer *, ntvdm_exe_session *);
void ntvdm_exe_dos_observer_stop(ntvdm_exe_dos_observer *);
