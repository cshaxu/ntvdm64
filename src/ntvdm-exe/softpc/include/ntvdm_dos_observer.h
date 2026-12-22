#pragma once
#include "task_observation.h"
#include "ntvdm-exe/session/session.h"

typedef struct {
    uint64_t occurrence, direct;
    USHORT psp;
} ntvdm_dos_occurrence;
typedef struct {
    worker_task_observer outbox;
    session *owner;
    DWORD cpu;
    uint64_t serial;
    ntvdm_dos_occurrence slots[256];
} ntvdm_dos_observer;
DWORD ntvdm_dos_observer_start(ntvdm_dos_observer *, session *);
void ntvdm_dos_observer_stop(ntvdm_dos_observer *);
