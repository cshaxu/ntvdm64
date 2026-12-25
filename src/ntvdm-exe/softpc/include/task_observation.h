#pragma once
#include <windows.h>
#include "common/protocol/vdm_protocol_interface.h"

#define WORKER_OBSERVATION_CAPACITY 128u
typedef struct {
    SRWLOCK lock;
    HANDLE stop, wake, drained, thread;
    common_dos_observation fifo[WORKER_OBSERVATION_CAPACITY];
    unsigned read, write;
    LONG gap;
} worker_task_observer;

DWORD worker_task_observer_start(worker_task_observer *);
BOOL worker_task_observer_offer(worker_task_observer *, const common_dos_observation *);
DWORD worker_task_observer_drain(worker_task_observer *);
void worker_task_observer_stop(worker_task_observer *);
