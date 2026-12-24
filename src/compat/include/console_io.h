#pragma once
#include <stddef.h>
#include <stdint.h>
#include "console_mouse.h"
#include "console_video.h"
#define CONSOLE_IO_VERSION 38u
/* SNAPSHOT_BEGIN/END freeze screen and cursor. A width of 80 requests DOS
 * geometry, input/output modes in input/character, code pages in count/mode,
 * route and font height in pointer_x/y. Native mode 1 selects embedded OEM. */
#define CONSOLE_IO_MAX_DATA_BYTES 1048576u
#define CONSOLE_IO_TILE_BYTES 16384u
#define CONSOLE_IO_TITLE_BYTES 128u
#define CONSOLE_IO_INPUT_CAPACITY 273u /* Keep the v32 burst limit. */
#define CONSOLE_IO_INPUT_RETURNABLE 1u
#define CONSOLE_IO_INPUT_LIVE_CAPACITY 100u
typedef struct { uint16_t character, attribute; } console_io_cell;
/* Only release sends the full native buffer. PUBLICATION_BEGIN declares mode=1 and extent.
 * PUBLICATION_END commits wide tiles, mode=revision, attribute, absolute
 * viewport and cursor (x,y,size,visible), viewport-relative pointer in
 * pointer_x/y (-1,-1 hidden), and RGB palette. Embedded BEGIN/END stay empty. */
typedef struct { uint32_t rgb[16]; } console_native_palette;
typedef struct {
    uint16_t type, reserved;
    union {
        struct { uint32_t key_down; uint16_t repeat, virtual_key, scan, character; uint32_t control; } key;
        struct { int16_t x,y; uint32_t buttons, control, flags; } mouse;
        console_frame_mouse_input frame;
        uint8_t raw[16];
    } event;
    uint32_t receipt_low, receipt_high;
} console_io_input;
enum {
    CONSOLE_IO_SCREEN_INFO=2, CONSOLE_IO_CURSOR_POSITION, CONSOLE_IO_CURSOR_INFO,
    CONSOLE_IO_FILL_CHARACTER, CONSOLE_IO_FILL_ATTRIBUTE, CONSOLE_IO_ATTRIBUTE=8,
    CONSOLE_IO_GET_MODE, CONSOLE_IO_SET_MODE, CONSOLE_IO_BARRIER, CONSOLE_IO_READ_CELLS_A,
    CONSOLE_IO_READ_CELLS_W, CONSOLE_IO_WRITE_CELLS_A, CONSOLE_IO_WRITE_CELLS_W, CONSOLE_IO_BUFFER_SIZE,
    CONSOLE_IO_WINDOW_RECT, CONSOLE_IO_READ_INPUT, CONSOLE_IO_PEEK_INPUT, CONSOLE_IO_GET_CURSOR_INFO,
    CONSOLE_IO_PREPEND_KEYS, CONSOLE_IO_CODE_PAGE, CONSOLE_IO_WINDOW_QUERY, CONSOLE_IO_GET_TITLE_A,
    CONSOLE_IO_SET_TITLE_A,
    CONSOLE_IO_VIDEO_BEGIN=32,
    CONSOLE_IO_VIDEO_DATA, CONSOLE_IO_VIDEO_TEXT,
    CONSOLE_IO_KEYBOARD_LAYOUT=37, CONSOLE_IO_READ_TEXT_CONFIGURATION=39, CONSOLE_IO_SNAPSHOT_BEGIN,
    CONSOLE_IO_SNAPSHOT_END, CONSOLE_IO_PUBLISH_TITLE_A, CONSOLE_IO_PUBLICATION_BEGIN,
    CONSOLE_IO_PUBLICATION_END, CONSOLE_IO_PUBLICATION_ABORT, CONSOLE_IO_PREPARE_TEXT_REGION,
    CONSOLE_IO_GET_HANDOFF_TITLE_A, CONSOLE_IO_PRESENT_BARRIER, CONSOLE_IO_WINDOW_MODAL
};
enum { CONSOLE_WINDOW_ICONIC=1, CONSOLE_WINDOW_CLIENT_RECT, CONSOLE_WINDOW_CLIENT_TO_SCREEN,
    CONSOLE_WINDOW_TEXT_FRAME_REQUIRED };
typedef struct {
    int32_t x, y, width, height, left, top, right, bottom, max_width, max_height;
    int16_t pointer_x, pointer_y;
    uint32_t attribute, character, count, mode, cursor_size, cursor_visible, input;
} console_io_state;
/* Visible rows in ascending order follow this header. Coordinates are absolute except the pointer. */
typedef struct { console_io_state state; uint32_t rows[3]; } console_native_frame;
typedef struct {
    uint32_t version, generation, sequence, operation, bytes;
    console_io_state state;
    uint32_t reserved;
    uint8_t *data;
} console_io_request;
typedef struct {
    uint32_t version, generation, sequence, result, error;
    console_io_state state;
    uint32_t bytes, reserved, padding;
    uint8_t *data;
} console_io_reply;
#define CONSOLE_IO_REQUEST_HEADER_BYTES ((uint32_t)offsetof(console_io_request,data))
#define CONSOLE_IO_REPLY_HEADER_BYTES ((uint32_t)offsetof(console_io_reply,data))
typedef char verify_wire_v38[CONSOLE_IO_REQUEST_HEADER_BYTES==96 && CONSOLE_IO_REPLY_HEADER_BYTES==104 &&
    sizeof(console_native_palette)==64 &&
    sizeof(console_io_input)==28 && offsetof(console_io_input,receipt_low)==20 && sizeof(console_frame_mouse_input)==16 && CONSOLE_IO_WINDOW_MODAL==49 ? 1:-1];
