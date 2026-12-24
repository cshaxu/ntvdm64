#pragma once
#include <windows.h>
#include "compat/include/console_io.h"
#include "compat/include/console_geometry.h"
static inline DWORD ntvwm_row_height(SMALL_RECT view,int rows,DWORD font)
{
    if(!rows)return font?font:16;
    return console_row_font_height(rows,font,view.Bottom-view.Top+1);
}
typedef struct { SMALL_RECT viewport; LONG x,y; DWORD buttons,font_height; BOOL ready,visible; } ntvwm_mouse;
DWORD ntvwm_mouse_geometry(ntvwm_mouse *,SMALL_RECT,DWORD);
DWORD ntvwm_mouse_input(ntvwm_mouse *,const console_frame_mouse_input *,INPUT_RECORD *,DWORD *);
COORD ntvwm_pointer_cell(const ntvwm_mouse *);
void ntvwm_mouse_compose(COORD,const console_video_description *,BYTE *);
DWORD ntvwm_frame_bounds(const CONSOLE_SCREEN_BUFFER_INFOEX *,const CONSOLE_CURSOR_INFO *,DWORD,const console_text_style *);
DWORD ntvwm_text_frame_pack(const CONSOLE_SCREEN_BUFFER_INFOEX *,const CONSOLE_CURSOR_INFO *,const CHAR_INFO *,DWORD,
    const console_text_style *,console_video_description *,BYTE **);
