#pragma once
#include <windows.h>
#include "console_io.h"
C_ASSERT(sizeof(INPUT_RECORD)==20 && sizeof(KEY_EVENT_RECORD)==16 && sizeof(MOUSE_EVENT_RECORD)==16 &&
    offsetof(INPUT_RECORD,Event.KeyEvent.dwControlKeyState)==offsetof(console_io_input,event.key.control) &&
    offsetof(INPUT_RECORD,Event.MouseEvent.dwControlKeyState)==offsetof(console_io_input,event.mouse.control) &&
    offsetof(INPUT_RECORD,Event)==offsetof(console_io_input,event));
static inline console_io_input console_encode_key(const KEY_EVENT_RECORD *k)
{
    console_io_input w={.type=KEY_EVENT};
    memcpy(&w.event,k,sizeof(*k));w.event.key.key_down=!!k->bKeyDown;
    return w;
}
static inline BOOL console_decode_key(const console_io_input *w,KEY_EVENT_RECORD *k)
{
    if(w->reserved || w->event.key.key_down>1)return FALSE;
    memcpy(k,&w->event,sizeof(*k));return TRUE;
}
typedef struct {
    HANDLE pipe,peer,event,failure_event,cancel;
    DWORD generation,sequence,failure,video_serial;
    BYTE reply[CONSOLE_IO_TILE_BYTES];
} ntcon_worker_client;
DWORD ntcon_worker_client_init(ntcon_worker_client *,HANDLE,HANDLE,HANDLE,uint32_t);
DWORD ntcon_worker_client_fail(ntcon_worker_client *,DWORD);
void ntcon_worker_client_dispose(ntcon_worker_client *);
DWORD ntcon_worker_exchange(ntcon_worker_client *,console_io_request *,console_io_reply *);
DWORD ntcon_worker_video(ntcon_worker_client *,const console_video_description *,const void *);
BOOL ntcon_worker_decode_input(const console_io_input *,INPUT_RECORD *);
DWORD ntcon_worker_prepend_keys_tagged(ntcon_worker_client *,const INPUT_RECORD *,const uint64_t *,DWORD,console_io_reply *);

int ntvdm_console_window_query(DWORD,LONG[4]);
