#pragma once
#include <string.h>
#include "compat/include/console_grid.h"
#include "compat/include/console_services.h"
#include "compat/include/console_video_buffer.h"

typedef struct frontend_console {
    HANDLE input,output;
    SMALL_RECT *logical_window;
    struct frontend_session *root;
    HANDLE publication_surface;
    SMALL_RECT publication_window;
    frontend_video video,alternate;
    DWORD publication_terminal_error,modal_holds;
    BOOL snapshot_held,title_valid,alternate_target;
    uint32_t title_epoch;
    char title[CONSOLE_IO_TITLE_BYTES];
} frontend_console;

// Select the receiver without copying video payload ownership on begin or abort.
static inline frontend_video *frontend_console_video(frontend_console *c)
{ return c->alternate_target ? &c->alternate : &c->video; }

static inline DWORD frontend_console_prepare_text(HANDLE out,SMALL_RECT *view,COORD size)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    if(!view || size.X<1 || size.Y<1)return ERROR_INVALID_PARAMETER;
    if(!GetConsoleScreenBufferInfo(out,&info))return GetLastError();
    SMALL_RECT full={0,0,(SHORT)(size.X-1),(SHORT)(size.Y-1)};
    if((info.dwSize.X!=size.X || info.dwSize.Y!=size.Y || memcmp(view,&full,sizeof(full))) &&
       !opennt_console_resize_grid(out,&size,GRID_FIT,NULL))return GetLastError();
    *view=full;
    return 0;
}

DWORD frontend_console_dispatch(frontend_console *,const console_io_request *,console_io_reply *);
DWORD frontend_channel_enter(frontend_console *,BOOL);
DWORD frontend_channel_leave(frontend_console *,BOOL,BOOL);
DWORD frontend_channel_control(frontend_console *,const console_io_request *,console_io_reply *);
DWORD frontend_channel_input(frontend_console *,const console_io_request *,INPUT_RECORD *,uint64_t *,DWORD *);
