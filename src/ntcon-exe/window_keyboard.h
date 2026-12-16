#ifndef FRONTEND_WINDOW_KEYBOARD_H
#define FRONTEND_WINDOW_KEYBOARD_H

#include <windows.h>
#include "lib-nxvm/lib/kvm-base/hotkey_interface.h"
#include "window_input_queue.h"

/* KVM owns key lifetimes. Only left/right Ctrl and Alt makes can be
 * deferred across batches. Keep their native payloads for lossless replay. */
typedef struct frontend_console_keys {
    kvm_hotkey_matcher matcher;
    INPUT_RECORD modifiers[2][2];
} frontend_console_keys;

typedef struct frontend_console_batch {
    frontend_console_keys *keys;
    INPUT_RECORD *next;
    const INPUT_RECORD *current;
    BOOL window;
} frontend_console_batch;

void frontend_console_keys_init(frontend_console_keys *keys);
/* Reserve four extra output records for makes deferred by earlier reads. */
DWORD frontend_console_key(frontend_console_batch *batch,const INPUT_RECORD *record);

/* Format conversion only. Call on the frontend input owner, passing its
 * reconciled native modifier/toggle state (including left/right Alt/Ctrl).
 * Do not query GetKeyState from the controller thread's unrelated input queue.
 * Physical scans remain physical; independent text uses the existing NT
 * scan-less/paste normalization, never a second keyboard translator. */
BOOL frontend_window_keyboard_record(const kvm_input_event *event,
    DWORD control_state, HKL layout, INPUT_RECORD *record);

/* Identity is physical scan plus extended side where available. Scan-less
 * Console records use a separate virtual-key namespace, so an ordinary scan
 * never aliases a scan-less key or the other Ctrl/Alt side. */
BOOL frontend_keyboard_key_identity(const KEY_EVENT_RECORD *key,unsigned *identity);

/* Caller supplies the records owned by its delivery boundary. Host shortcuts
 * must be consumed before accept. A queued record is not a worker receipt. */
typedef struct frontend_window_keyboard_state {
    KEY_EVENT_RECORD held[768];
    lib_u64 source_identity;
    DWORD locks;
    unsigned held_count;
    BOOL releasing, retiring;
} frontend_window_keyboard_state;

/* Accept an original Console-shaped record after the caller's source and
 * ownership checks. Character-only packets do not establish a held key. */
BOOL frontend_keyboard_accept_record(frontend_window_keyboard_state *state,
    lib_u64 source_identity,const KEY_EVENT_RECORD *key);

BOOL frontend_window_keyboard_accept(frontend_window_keyboard_state *state,
    const kvm_input_event *event, DWORD control_state, HKL layout, INPUT_RECORD *record);
/* Temporary focus loss releases keys but retains source identity. Permanent
 * retirement also clears identity after every recorded break is delivered.
 * The input owner drains releases before accepting the next source/event. */
void frontend_window_keyboard_release_begin(frontend_window_keyboard_state *state, BOOL retiring);
BOOL frontend_window_keyboard_release_next(frontend_window_keyboard_state *state, INPUT_RECORD *record);

/* Console records need Windows' layout translation even while DOS owns I/O:
 * unread records can be returned to a native cooked reader. Use
 * exclusively on the frontend input-owner thread (not the Window message
 * thread). Reset on backend/source retirement before reusing that thread. */
typedef struct frontend_console_keyboard {
    HKL layout;
    DWORD thread;
} frontend_console_keyboard;
#define FRONTEND_CONSOLE_KEY_RECORDS 16
DWORD frontend_console_keyboard_reset(frontend_console_keyboard *);
DWORD frontend_console_keyboard_records(frontend_console_keyboard *,
    const kvm_input_event *,const INPUT_RECORD *,HKL,
    INPUT_RECORD [FRONTEND_CONSOLE_KEY_RECORDS],DWORD *);

typedef DWORD (*frontend_keyboard_sink)(void *,const INPUT_RECORD *,DWORD);
typedef struct frontend_keyboard_delivery {
    frontend_window_keyboard_state physical;
    frontend_console_keyboard console_records;
} frontend_keyboard_delivery;
/* Caller serializes dispatch and does not change backend until retirement.
 * A failed sink is terminal: translation state must not be replayed. */
DWORD frontend_keyboard_dispatch(frontend_keyboard_delivery *,
    const frontend_window_input *,frontend_keyboard_sink,void *);

#endif
