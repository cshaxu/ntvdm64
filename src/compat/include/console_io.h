#ifndef NTVDM_CONSOLE_IO_H
#define NTVDM_CONSOLE_IO_H
#include <stddef.h>
#include <stdint.h>
#include "console_video.h"
#include "console_mouse.h"

/* Direct worker/frontend wire header; no pointers or native resource
 * identities cross the pipe.  Local payload pointers below are explicitly
 * process-local staging only.  Peers are authenticated by BaseSrv attachment. */
#define CONSOLE_IO_VERSION 32u
/* One-hop worker -> launcher stream routing, not an authorization token.
 * Versioned name; three low bits designate worker-local interactive endpoints.
 * File/pipe handles remain actual inherited resources. Consume before launch. */
#define CONSOLE_COMMAND_STREAMS_ENV "NTVDM_COMMAND_STREAMS_V1"
#define CONSOLE_COMMAND_CWD "NTVDM_COMMAND_CWD_V1"
#define CONSOLE_COMMAND_CWD_W L"NTVDM_COMMAND_CWD_V1"
#define CONSOLE_COMMAND_STREAMS_ENTRY "NTVDM_COMMAND_STREAMS_V1="
#define CONSOLE_COMMAND_STREAMS_WENTRY L"NTVDM_COMMAND_STREAMS_V1="
/* Every record carries exactly `bytes` payload bytes after its fixed wire
 * header.  `data` is a process-local borrowed/owned pointer and never crosses
 * the pipe.  The hard maximum bounds allocation and malformed-peer recovery;
 * it does not make ordinary records allocate or transmit a MiB. */
#define CONSOLE_IO_MAX_DATA_BYTES (1024u*1024u)
/* Some Console APIs are intentionally tiled independently of pipe framing. */
#define CONSOLE_IO_TILE_BYTES 16384u
#define CONSOLE_IO_TITLE_BYTES 128u
typedef struct console_io_cell {
    uint16_t character,attribute;
} console_io_cell;
typedef struct console_io_input {
    /* FRAME_MOUSE: x/y are signed content-pixel deltas, flags is action,
     * control is Windows modifier bits, menu/focus are width/height. Other
     * fields must be zero. Ordinary Windows tags retain their native shape. */
    uint32_t type,flags,control,repeat,virtual_key,scan,character,key_down;
    int32_t x,y;
    uint32_t buttons,menu,focus;
    /* Frontend-issued input receipt; zero for input without an attributable
     * physical event. It is an opaque channel-local correlation value. */
    uint32_t receipt_low,receipt_high;
} console_io_input;
typedef char console_io_input_wire_size_check[(sizeof(console_io_input)==60u) ? 1 : -1];
#define CONSOLE_IO_INPUT_CAPACITY (CONSOLE_IO_TILE_BYTES/sizeof(console_io_input))
/* READ_INPUT: caller may later return these receipts through PREPEND_KEYS. */
#define CONSOLE_IO_INPUT_RETURNABLE 1u
/* Maximum live return receipts supplied by a reader with READ_INPUT. */
#define CONSOLE_IO_INPUT_LIVE_CAPACITY 100u
enum console_io_operation {
    CONSOLE_IO_WRITE = 1,
    CONSOLE_IO_SCREEN_INFO,
    CONSOLE_IO_CURSOR_POSITION,
    CONSOLE_IO_CURSOR_INFO,
    CONSOLE_IO_FILL_CHARACTER,
    CONSOLE_IO_FILL_ATTRIBUTE,
    CONSOLE_IO_SCROLL,
    CONSOLE_IO_ATTRIBUTE,
    CONSOLE_IO_GET_MODE,
    CONSOLE_IO_SET_MODE,
    CONSOLE_IO_BARRIER,
    CONSOLE_IO_READ_CELLS_A,
    CONSOLE_IO_READ_CELLS_W,
    CONSOLE_IO_WRITE_CELLS_A,
    CONSOLE_IO_WRITE_CELLS_W,
    CONSOLE_IO_BUFFER_SIZE,
    CONSOLE_IO_WINDOW_RECT,
    CONSOLE_IO_READ_INPUT,
    CONSOLE_IO_PEEK_INPUT,
    CONSOLE_IO_GET_CURSOR_INFO,
    CONSOLE_IO_PREPEND_KEYS,
    CONSOLE_IO_CODE_PAGE,
    CONSOLE_IO_WINDOW_QUERY,
    CONSOLE_IO_GET_TITLE_A,
    CONSOLE_IO_SET_TITLE_A,
    CONSOLE_IO_GET_POINTER,
    CONSOLE_IO_SET_POINTER,
    CONSOLE_IO_GET_POINTER_CLIP,
    CONSOLE_IO_SET_POINTER_CLIP,
    CONSOLE_IO_CURRENT_FONT,
    CONSOLE_IO_FONT_SIZE,
    CONSOLE_IO_VIDEO_BEGIN,
    CONSOLE_IO_VIDEO_DATA,
    CONSOLE_IO_VIDEO_TEXT,
    CONSOLE_IO_GET_DISPLAY_MODE,
    CONSOLE_IO_SET_DISPLAY_MODE,
    CONSOLE_IO_KEYBOARD_LAYOUT,
    /* Wire value 38 was frontend activation; retired. Ownership is RPC-only. */
    /* state.count = byte offset, state.mode = revision (zero starts read).
     * Reply count = total bytes, mode = revision; data is the record's
     * actual bounded payload.
     * No published text configuration returns ERROR_NOT_FOUND. */
    CONSOLE_IO_READ_TEXT_CONFIGURATION = 39,
    /* Native worker copies a multi-tile frontend screen while its channel
     * owns the frontend I/O lock. The channel releases it on END or EOF. */
    CONSOLE_IO_SNAPSHOT_BEGIN,
    CONSOLE_IO_SNAPSHOT_END,
    /* Worker-owned Console title for the active Window caption. This does
     * not change the frontend's native Console title or execution owner. */
    CONSOLE_IO_PUBLISH_TITLE_A,
    /* Stage a complete text publication without changing committed state.
     * END atomically commits geometry/cells/cursor/frame; ABORT discards it.
     * Activation, input and seed snapshots are prohibited within the batch. */
    CONSOLE_IO_PUBLICATION_BEGIN,
    CONSOLE_IO_PUBLICATION_END,
    CONSOLE_IO_PUBLICATION_ABORT,
    /* Active owner requests exact storage dimensions in width/height.
     * Rebase the current viewport and retain original cell-grid resize rules.
     * Device-mode selection belongs to the caller, never the frontend. */
    CONSOLE_IO_PREPARE_TEXT_REGION,
    /* Copied caption of the logical Console at ownership handoff. */
    CONSOLE_IO_GET_HANDOFF_TITLE_A,
    /* Final native-CUI handoff only. state.mode is the complete VIDEO frame
     * serial that must have been committed by NTCON's presentation thread.
     * It deliberately is not the ordinary logical CONSOLE_IO_BARRIER. */
    CONSOLE_IO_PRESENT_BARRIER,
    /* state.mode selects acquire/release; state.count is the number of holds. */
    CONSOLE_IO_WINDOW_MODAL
};
enum console_io_window_query {
    CONSOLE_WINDOW_ICONIC=1,
    CONSOLE_WINDOW_CLIENT_RECT,
    CONSOLE_WINDOW_CLIENT_TO_SCREEN,
    CONSOLE_WINDOW_TEXT_FRAME_REQUIRED,
    /* Receiver owns a physical display, not a native scrollback buffer. */
    CONSOLE_WINDOW_PRESENTATION_ONLY
};
typedef struct console_io_state {
    int32_t x,y,width,height,left,top,right,bottom,max_width,max_height;
    int32_t clip_left,clip_top,clip_right,clip_bottom;
    uint32_t attribute,character,count,mode,cursor_size,cursor_visible;
    uint32_t input,has_clip;
} console_io_state;
typedef struct console_io_request {
    uint32_t version,generation,sequence,operation,bytes;
    console_io_state state;
    /* Keeps the wire header fixed-width on both i386 and AMD64. */
    uint32_t reserved;
    /* Local-only borrowed payload; never crosses the pipe. */
    uint8_t *data;
} console_io_request;
typedef struct console_io_reply {
    uint32_t version,generation,sequence,result,error;
    console_io_state state;
    uint32_t bytes;
    /* Keeps the wire header fixed-width on both i386 and AMD64. */
    uint32_t reserved,padding;
    /* Local-only response storage; never crosses the pipe. */
    uint8_t *data;
} console_io_reply;

#define CONSOLE_IO_REQUEST_HEADER_BYTES ((uint32_t)offsetof(console_io_request,data))
#define CONSOLE_IO_REPLY_HEADER_BYTES ((uint32_t)offsetof(console_io_reply,data))
typedef char console_io_request_wire_header_is_fixed[(CONSOLE_IO_REQUEST_HEADER_BYTES==112u) ? 1 : -1];
typedef char console_io_reply_wire_header_is_fixed[(CONSOLE_IO_REPLY_HEADER_BYTES==120u) ? 1 : -1];
static inline const uint8_t *console_io_request_payload(const console_io_request *request)
{
    return request ? request->data : NULL;
}
static inline uint8_t *console_io_reply_payload(console_io_reply *reply)
{
    return reply ? reply->data : NULL;
}
#endif
