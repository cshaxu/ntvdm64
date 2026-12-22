#pragma once
#include "window_input_queue.h"
#include "lib-nxvm/lib/kvm-base/hotkey_interface.h"

typedef struct frontend_console_keys {
    kvm_hotkey_matcher matcher;
    INPUT_RECORD pending[4];
} frontend_console_keys;
typedef struct frontend_console_batch {
    frontend_console_keys *keys;
    INPUT_RECORD *next;
    const INPUT_RECORD *current;
    BOOL window;
} frontend_console_batch;
void frontend_console_keys_init(frontend_console_keys *);
DWORD frontend_console_key(frontend_console_batch *,const INPUT_RECORD *);

typedef struct frontend_window_keyboard_state {
    KEY_EVENT_RECORD held[768];
    lib_u64 source_identity;
    DWORD locks, held_count;
    BOOL releasing, retiring;
} frontend_window_keyboard_state;
BOOL frontend_keyboard_key_identity(const KEY_EVENT_RECORD *,unsigned *);
BOOL frontend_keyboard_accept_record(frontend_window_keyboard_state *,lib_u64,const KEY_EVENT_RECORD *);
BOOL frontend_window_keyboard_record(const kvm_input_event *,DWORD,HKL,INPUT_RECORD *);
BOOL frontend_window_keyboard_accept(frontend_window_keyboard_state *,const kvm_input_event *,DWORD,HKL,INPUT_RECORD *);
void frontend_window_keyboard_release_begin(frontend_window_keyboard_state *,BOOL);
BOOL frontend_window_keyboard_release_next(frontend_window_keyboard_state *,INPUT_RECORD *);

#define FRONTEND_CONSOLE_KEY_RECORDS 16
typedef struct frontend_console_keyboard { HKL layout; DWORD thread; } frontend_console_keyboard;
typedef struct frontend_keyboard_delivery {
    frontend_window_keyboard_state physical;
    frontend_console_keyboard console_records;
} frontend_keyboard_delivery;
typedef DWORD (*frontend_keyboard_sink)(void *,const INPUT_RECORD *,DWORD);
DWORD frontend_console_keyboard_reset(frontend_console_keyboard *);
DWORD frontend_console_keyboard_records(frontend_console_keyboard *,const kvm_input_event *,
    const INPUT_RECORD *,HKL,INPUT_RECORD *,DWORD *);
DWORD frontend_keyboard_dispatch(frontend_keyboard_delivery *,const frontend_window_input *,frontend_keyboard_sink,void *);
