#ifndef FRONTEND_WINDOW_INPUT_QUEUE_H
#define FRONTEND_WINDOW_INPUT_QUEUE_H

#include <windows.h>
#include "lib-nxvm/lib/kvm-base/event_interface.h"

#define FRONTEND_WINDOW_INPUT_CAPACITY 256u

typedef struct frontend_window_input {
    kvm_input_event event;
    DWORD control_state;
    HKL keyboard_layout;
    DWORD ui_thread_id;
} frontend_window_input;

/* The copied Window-input channel to the frontend I/O owner. Admission at
 * this boundary can mute content during a worker handoff without changing
 * the native Window's focus or capture. */
typedef struct frontend_window_input_queue {
    SRWLOCK lock;
    frontend_window_input events[FRONTEND_WINDOW_INPUT_CAPACITY];
    unsigned head, count;
    BOOL suspended;
    ULONGLONG resumed;
    lib_u64 source_identity;
    lib_u32 mouse_buttons, suppressed_buttons;
    BYTE keys[512];  /* PC scan plus extended side, including held old keys. */
} frontend_window_input_queue;

void frontend_window_input_queue_create(frontend_window_input_queue *queue);
BOOL frontend_window_input_queue_push(frontend_window_input_queue *queue,
    const kvm_input_event *event,BOOL *queued);
lib_u64 frontend_window_input_queue_suspend(frontend_window_input_queue *queue,BOOL suspend);
BOOL frontend_window_input_queue_pop(frontend_window_input_queue *queue,
    frontend_window_input *event);

#endif
