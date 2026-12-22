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
void ntvwm_mouse_compose(COORD cell,const console_video_description *,BYTE *);
static inline DWORD ntvwm_frame_bounds(const CONSOLE_SCREEN_BUFFER_INFOEX *s,const CONSOLE_CURSOR_INFO *cursor,
    DWORD total,const console_text_style *font)
{
    SMALL_RECT r=s->srWindow;
    if(!cursor->dwSize || cursor->dwSize>100 || font->attribute_font_select>1 ||
       !font->font_height || font->font_height>32 || r.Left<0 || r.Top<0 || r.Right<r.Left || r.Bottom<r.Top ||
       r.Right>=s->dwSize.X || r.Bottom>=s->dwSize.Y || total!=(DWORD)s->dwSize.X*s->dwSize.Y)return ERROR_INVALID_DATA;
    if(r.Right-r.Left>=160 || r.Bottom-r.Top>=96)return ERROR_NOT_SUPPORTED;
    return 0;
}
DWORD ntvwm_text_frame_pack(const CONSOLE_SCREEN_BUFFER_INFOEX *,const CONSOLE_CURSOR_INFO *,const CHAR_INFO *,DWORD,
    const console_text_style *,console_video_description *,BYTE **);
