#pragma once
#include <windows.h>
#include "compat/console/console_io_interface.h"
#include "compat/console/console_geometry_interface.h"
static inline DWORD ntvwm_exe_row_height(SMALL_RECT view,int rows,DWORD font)
{
    if(!rows)return font?font:16;
    return compat_console_row_font_height(rows,font,view.Bottom-view.Top+1);
}
typedef struct { SMALL_RECT viewport; LONG x,y; DWORD buttons,font_height; BOOL ready,visible; } ntvwm_exe_mouse;
DWORD ntvwm_exe_mouse_geometry(ntvwm_exe_mouse *,SMALL_RECT,DWORD);
DWORD ntvwm_exe_mouse_input(ntvwm_exe_mouse *,const compat_console_frame_mouse_input *,INPUT_RECORD *,DWORD *);
COORD ntvwm_exe_pointer_cell(const ntvwm_exe_mouse *);
void ntvwm_exe_mouse_compose(COORD,const compat_console_video_description *,BYTE *);
DWORD ntvwm_exe_frame_bounds(const CONSOLE_SCREEN_BUFFER_INFOEX *,const CONSOLE_CURSOR_INFO *,DWORD,const compat_console_text_style *);
DWORD ntvwm_exe_text_frame_pack(const CONSOLE_SCREEN_BUFFER_INFOEX *,const CONSOLE_CURSOR_INFO *,const CHAR_INFO *,DWORD,
    const compat_console_text_style *,compat_console_video_description *,BYTE **);
