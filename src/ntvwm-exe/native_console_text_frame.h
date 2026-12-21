#pragma once
#include <windows.h>
#include "compat/include/console_io.h"
typedef struct {BOOL ready,visible; SMALL_RECT viewport; DWORD font_height,buttons; LONG x,y;} ntvwm_mouse;
static __inline COORD ntvwm_pointer_cell(const ntvwm_mouse *mouse)
{
    if(!mouse->ready || !mouse->visible)return (COORD){-1,-1};
    return (COORD){(SHORT)(mouse->x/8),(SHORT)(mouse->y/mouse->font_height)};
}
DWORD ntvwm_mouse_geometry(ntvwm_mouse *,SMALL_RECT,DWORD);
DWORD ntvwm_mouse_input(ntvwm_mouse *,const console_frame_mouse_input *,INPUT_RECORD *,DWORD *);
void ntvwm_mouse_compose(const ntvwm_mouse *,const console_video_description *,BYTE *);
DWORD ntvwm_text_frame_pack(const CONSOLE_SCREEN_BUFFER_INFOEX *,const CONSOLE_CURSOR_INFO *,const CHAR_INFO *,DWORD,
    const console_text_style *,console_video_description *,BYTE **);
