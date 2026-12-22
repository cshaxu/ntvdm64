#pragma once
#include "presentation.h"
#include "native_console_text_frame.h"
#include "compat/include/console_services.h"
#include "compat/include/publication.h"
typedef struct {
    CONSOLE_SCREEN_BUFFER_INFOEX info;
    CONSOLE_CURSOR_INFO cursor;
    COORD pointer;
    BOOL titled;
    char title[CONSOLE_IO_TITLE_BYTES];
    /* Unicode cells follow this header in the publication packet. */
} NativeSample;
struct ntvwm_presentation {
    CRITICAL_SECTION lock;
    ntcon_worker_client channel;
    worker_base_publication *publisher;
    ntvwm_mouse mouse;
    BOOL has_handoff_font,cells_only,title_valid;
    console_text_style handoff_font;
    NativeSample *sample;
    CHAR_INFO *committed;
    COORD size;
    char title[CONSOLE_IO_TITLE_BYTES];
};
DWORD ntvwm_presentation_exchange(ntvwm_presentation *,console_io_request *,console_io_reply *);
DWORD ntvwm_presentation_text(ntvwm_presentation *,const console_video_description *,const void *,SIZE_T);
void ntvwm_publication_set_cells(ntvwm_presentation *,CHAR_INFO *,COORD);
DWORD ntvwm_commit_page(ntvwm_presentation *,const NativeSample *,const console_video_description *,BYTE *);
