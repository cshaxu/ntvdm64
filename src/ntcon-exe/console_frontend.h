#ifndef FRONTEND_CONSOLE_H
#define FRONTEND_CONSOLE_H
#include <windows.h>
#include "compat/include/console_io.h"
#include "compat/include/console_video_buffer.h"

/* One explicit frontend instance. These handles never enter the wire. */
typedef struct frontend_console {
    HANDLE input,output;
    uint32_t generation,sequence;
    /* Borrowed session geometry, protected by enter/leave. Physical Console
     * clipping is presentation only and must not become worker geometry. */
    SMALL_RECT *logical_window;
    frontend_video video;
    void *io_context;
    DWORD (*prepare_text)(void *,COORD);
    /* Standalone receivers may defer byte commit until dependent storage is
     * prepared; private owned fixtures can use the codec's automatic commit. */
    DWORD (*video_data)(void *,uint32_t,uint32_t,const void *,uint32_t);
    DWORD (*enter)(void *);
    void (*leave)(void *);
    /* Frontend-local shared-screen transaction; not a worker/IPC callback. */
    DWORD (*screen_begin)(void *);
    DWORD (*screen_end)(void *,BOOL);
    DWORD (*snapshot_begin)(void *);
    DWORD (*snapshot_end)(void *);
    DWORD (*publication)(void *,uint32_t);
    /* Called while enter's I/O lock is held; policy only, no UI mutation. */
    BOOL (*text_frame_required)(void *);
    /* The Window presentation, not DOS, owns the host pointer clip. */
    BOOL (*window_clip_owned)(void *);
    DWORD (*window_modal)(void *,BOOL,DWORD);
    /* A successful DOS Console title change wakes NTCON presentation. */
    void (*title_changed)(void *);
    /* Copied caption metadata, not a SetConsoleTitle on the root Console. */
    void (*publish_title)(void *,const char *);
    DWORD (*handoff_title)(void *,char *,DWORD);
    /* Copied input owned by frontend; callbacks hold the enter lock.
     * On success read_input fills a receipt for every returned record,
     * including the peek prefix. Use zero for untagged records. */
    DWORD (*read_input)(void *,BOOL,BOOL,INPUT_RECORD *,uint64_t *,DWORD,DWORD *,const uint64_t *,DWORD);
    DWORD (*prepend_input)(void *,const INPUT_RECORD *,const uint64_t *,DWORD);
    DWORD (*read_text_configuration)(void *,DWORD,DWORD,console_io_reply *);
} frontend_console;
DWORD frontend_console_dispatch(frontend_console *,const console_io_request *,
    console_io_reply *);
/* Storage conversion accepts explicit dimensions; it selects no device mode.
 * Caller serializes access and owns the returned logical viewport. */
DWORD frontend_console_prepare_text(HANDLE,SMALL_RECT *,COORD);
#endif
