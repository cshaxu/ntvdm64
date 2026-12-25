#pragma once
#include "presentation.h"
#include "native_text.h"
#include "compat/console/console_services_interface.h"
#include "compat/console/publication_interface.h"
typedef struct {
    CONSOLE_SCREEN_BUFFER_INFOEX info;
    CONSOLE_CURSOR_INFO cursor;
    COORD pointer;
    BOOL titled,snapshot;
    char title[COMPAT_CONSOLE_IO_TITLE_BYTES];
    /* Unicode cells follow this header in the publication packet. */
} ntvwm_exe_native_sample_t;
struct ntvwm_exe_presentation {
    CRITICAL_SECTION lock;
    compat_console_ntcon_worker_client channel;
    compat_console_worker_base_publication *publisher;
    ntvwm_exe_mouse mouse;
    BOOL has_handoff_font,cells_only,title_valid;
    int handoff_rows;
    compat_console_text_style handoff_font;
    ntvwm_exe_native_sample_t *sample;
    CHAR_INFO *visible;
    SMALL_RECT committed;
    char title[COMPAT_CONSOLE_IO_TITLE_BYTES];
};
DWORD ntvwm_exe_presentation_exchange(ntvwm_exe_presentation *,compat_console_io_request *,compat_console_io_reply *);
DWORD ntvwm_exe_presentation_text(ntvwm_exe_presentation *,const compat_console_video_description *,const void *,SIZE_T);
DWORD ntvwm_exe_commit_page(ntvwm_exe_presentation *,const ntvwm_exe_native_sample_t *,const compat_console_video_description *,BYTE *);
