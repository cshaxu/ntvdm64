#pragma once
#include "console_services_interface.h"
#include "../include/host_context.h"
#include "../include/console_graphics.h"
#include "input_readiness_interface.h"
typedef struct compat_console_endpoint {
    compat_console_ntcon_worker_client channel;
    CRITICAL_SECTION lock,palette_lock;
    HANDLE input_identity,output_identity;
    compat_console_graphics *graphics;
    compat_console_worker_base_publication *publisher;
    compat_console_input_readiness *input_readiness;
    struct compat_console_activation *activation;
    PALETTEENTRY palette[16]; BOOL has_palette;
    /* XP imports up to 80x50 once on entry/resume. Never updated by VGA writes. */
    compat_console_dos_snapshot inherited;
    compat_console_io_state dos;
    SHORT inherited_rows,first_row;
    volatile LONG window;
} compat_console_endpoint;
static inline compat_console_endpoint *compat_console_current(void) {
    compat_host_context *ctx=compat_host_context_current();
    return ctx ? (compat_console_endpoint *)ctx->console_endpoint : NULL;
}
DWORD compat_console_send_video_copy(void *,const void *,SIZE_T);
DWORD compat_console_window_modal(compat_console_endpoint *,BOOL,DWORD);

DWORD compat_console_endpoint_call(compat_console_endpoint *,compat_console_io_request *,compat_console_io_state *,void *,DWORD);
DWORD compat_console_handle_kind(HANDLE);
