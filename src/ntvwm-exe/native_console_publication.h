#pragma once
#include "native_console_text_frame.h"
#include "compat/include/console_services.h"
#include "compat/include/publication.h"
typedef struct {
    DWORD total;
    COORD pointer;
    CONSOLE_SCREEN_BUFFER_INFOEX info;
    CONSOLE_CURSOR_INFO cursor;
    BOOL title_read;
    char title[CONSOLE_IO_TITLE_BYTES];
} native_publication;
typedef struct ntvwm_presentation {
    ntcon_worker_client channel;
    CRITICAL_SECTION lock;
    worker_base_publication *publisher;
    native_publication *captured;
    ntvwm_mouse mouse;
    BOOL has_handoff_font,title_valid,cells_only;
    console_text_style handoff_font;
    CHAR_INFO *cells;
    DWORD total,width;
    char title[CONSOLE_IO_TITLE_BYTES];
} ntvwm_presentation;
void ntvwm_publication_set_cells(ntvwm_presentation *,CHAR_INFO *,DWORD,DWORD);
DWORD ntvwm_presentation_exchange(ntvwm_presentation *,console_io_request *,console_io_reply *);
DWORD ntvwm_presentation_text(ntvwm_presentation *,const console_video_description *,const void *,SIZE_T);
DWORD ntvwm_publish_page(ntvwm_presentation *,const native_publication *,const console_video_description *,const BYTE *);
