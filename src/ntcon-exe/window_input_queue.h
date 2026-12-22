#pragma once
#include <windows.h>
#include "lib-nxvm/lib/kvm-base/event_interface.h"

#define FRONTEND_WINDOW_INPUT_CAPACITY 256u
typedef struct frontend_window_input {
    kvm_input_event event;
    DWORD control_state;
    HKL keyboard_layout;
    DWORD ui_thread_id;
} frontend_window_input;
typedef struct frontend_window_input_queue {
    SRWLOCK lock;
    unsigned read, used;
    frontend_window_input fifo[FRONTEND_WINDOW_INPUT_CAPACITY];
    lib_u64 source, resumed;
    BOOL suspended;
    BYTE key[512];
    DWORD buttons, blocked;
} frontend_window_input_queue;
void frontend_window_input_queue_create(frontend_window_input_queue *);
BOOL frontend_window_input_queue_push(frontend_window_input_queue *,const kvm_input_event *,BOOL *);
BOOL frontend_window_input_queue_pop(frontend_window_input_queue *,frontend_window_input *);
lib_u64 frontend_window_input_queue_suspend(frontend_window_input_queue *,BOOL);
