#pragma once
#include <windows.h>
#include "console_io_interface.h"
C_ASSERT(sizeof(INPUT_RECORD)==20 && sizeof(KEY_EVENT_RECORD)==16 && sizeof(MOUSE_EVENT_RECORD)==16 &&
    offsetof(INPUT_RECORD,Event.KeyEvent.dwControlKeyState)==offsetof(compat_console_io_input,event.key.control) &&
    offsetof(INPUT_RECORD,Event.MouseEvent.dwControlKeyState)==offsetof(compat_console_io_input,event.mouse.control) &&
    offsetof(INPUT_RECORD,Event)==offsetof(compat_console_io_input,event));
static inline void compat_console_encode_palette(uint32_t *rgb,const COLORREF *c)
{
    for(int i=0;i<16;i++)rgb[i]=RGB(GetBValue(c[i]),GetGValue(c[i]),GetRValue(c[i]));
}
static inline compat_console_io_input compat_console_encode_key(const KEY_EVENT_RECORD *src) {
    compat_console_io_input input={.type=KEY_EVENT};
    memcpy(&input.event,src,sizeof *src);
    input.event.key.key_down=src->bKeyDown!=0;
    return input;
}
static inline BOOL compat_console_ntcon_worker_decode_input(const compat_console_io_input *src,INPUT_RECORD *dst){
    if(src->reserved)return FALSE;
    switch(src->type){
    case KEY_EVENT:if(src->event.key.key_down>1)return FALSE;break;
    case COMPAT_CONSOLE_INPUT_FRAME_MOUSE:if(!compat_console_frame_mouse_input_valid(&src->event.frame))return FALSE;break;
    case MENU_EVENT:case FOCUS_EVENT:case WINDOW_BUFFER_SIZE_EVENT:case MOUSE_EVENT:break;
    default:return FALSE;
    }
    memcpy(dst,src,sizeof *dst);
    return TRUE;
}
typedef struct {
    HANDLE pipe,peer,event,failure_event,cancel;
    DWORD generation,sequence,failure,video_serial;
    BYTE reply[COMPAT_CONSOLE_IO_TILE_BYTES];
} compat_console_ntcon_worker_client;
DWORD compat_console_ntcon_worker_client_init(compat_console_ntcon_worker_client *,HANDLE,HANDLE,HANDLE,uint32_t);
DWORD compat_console_ntcon_worker_client_fail(compat_console_ntcon_worker_client *,DWORD);
void compat_console_ntcon_worker_client_dispose(compat_console_ntcon_worker_client *);
DWORD compat_console_ntcon_worker_exchange(compat_console_ntcon_worker_client *,compat_console_io_request *,compat_console_io_reply *);
DWORD compat_console_ntcon_worker_video(compat_console_ntcon_worker_client *,const compat_console_video_description *,const void *,const compat_console_io_state *);
DWORD compat_console_ntcon_worker_prepend_keys(compat_console_ntcon_worker_client *,const INPUT_RECORD *,DWORD,compat_console_io_reply *);
