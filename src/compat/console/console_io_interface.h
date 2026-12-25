#pragma once
#include <stddef.h>
#include <stdint.h>
#include "console_mouse_interface.h"
#include "console_video_interface.h"
#define COMPAT_CONSOLE_IO_VERSION 41u
#define COMPAT_CONSOLE_IO_MAX_DATA_BYTES 1048576u
#define COMPAT_CONSOLE_IO_TILE_BYTES 16384u
#define COMPAT_CONSOLE_IO_TITLE_BYTES 128u
#define COMPAT_CONSOLE_IO_INPUT_CAPACITY 273u /* Keep the v32 burst limit. */
typedef struct { uint16_t character, attribute; } compat_console_io_cell;
/* Native release uses VIDEO_BEGIN + VIDEO_DATA with the full CHAR_INFO grid.
 * The final DATA carries absolute viewport and cursor, relative pointer,
 * mode=serial and count=byte offset. Embedded OEM keeps its own batch. */
typedef struct {
    uint16_t type, reserved;
    union {
        struct { uint32_t key_down; uint16_t repeat, virtual_key, scan, character; uint32_t control; } key;
        struct { int16_t x,y; uint32_t buttons, control, flags; } mouse;
        compat_console_frame_mouse_input frame;
        uint8_t raw[16];
    } event;
} compat_console_io_input;
enum {
    COMPAT_CONSOLE_IO_SCREEN_INFO=2, COMPAT_CONSOLE_IO_CURSOR_POSITION, COMPAT_CONSOLE_IO_CURSOR_INFO,
    COMPAT_CONSOLE_IO_FILL_CHARACTER, COMPAT_CONSOLE_IO_FILL_ATTRIBUTE, COMPAT_CONSOLE_IO_ATTRIBUTE=8,
    COMPAT_CONSOLE_IO_GET_MODE, COMPAT_CONSOLE_IO_SET_MODE, COMPAT_CONSOLE_IO_BARRIER, COMPAT_CONSOLE_IO_READ_CELLS_A,
    COMPAT_CONSOLE_IO_READ_CELLS_W, COMPAT_CONSOLE_IO_WRITE_CELLS_A, COMPAT_CONSOLE_IO_WRITE_CELLS_W, COMPAT_CONSOLE_IO_BUFFER_SIZE,
    COMPAT_CONSOLE_IO_WINDOW_RECT, COMPAT_CONSOLE_IO_READ_INPUT, COMPAT_CONSOLE_IO_GET_CURSOR_INFO,
    COMPAT_CONSOLE_IO_PREPEND_KEYS, COMPAT_CONSOLE_IO_CODE_PAGE, COMPAT_CONSOLE_IO_GET_TITLE_A=23,
    COMPAT_CONSOLE_IO_SET_TITLE_A,
    COMPAT_CONSOLE_IO_VIDEO_BEGIN=32,
    COMPAT_CONSOLE_IO_VIDEO_DATA, COMPAT_CONSOLE_IO_VIDEO_TEXT,
    COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION=39, COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN,
    COMPAT_CONSOLE_IO_SNAPSHOT_END, COMPAT_CONSOLE_IO_PUBLISH_TITLE_A, COMPAT_CONSOLE_IO_PUBLICATION_BEGIN,
    COMPAT_CONSOLE_IO_PUBLICATION_END, COMPAT_CONSOLE_IO_PUBLICATION_ABORT, COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION,
    COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A, COMPAT_CONSOLE_IO_PRESENT_BARRIER, COMPAT_CONSOLE_IO_WINDOW_MODAL, COMPAT_CONSOLE_IO_DOS_SNAPSHOT
};
/* DOS imports one OEM page. The borrowed HWND identifies the host console,
 * never the KVM window. Native SNAPSHOT_BEGIN/END still protect wide tiles. */
typedef struct {
    uint32_t hwnd,layout_error;
    char layout[9],reserved[3];
    compat_console_io_cell cells[80*50];
} compat_console_dos_snapshot;
#define COMPAT_CONSOLE_DOS_SNAPSHOT_BYTES(rows) (offsetof(compat_console_dos_snapshot,cells)+80*(rows)*sizeof(compat_console_io_cell))
typedef struct {
    int32_t x, y, width, height, left, top, right, bottom, max_width, max_height;
    int16_t pointer_x, pointer_y;
    uint32_t attribute, character, count, mode, cursor_size, cursor_visible, input;
} compat_console_io_state;
/* Visible rows in ascending order follow this header. Coordinates are absolute except the pointer. */
typedef struct { compat_console_io_state state; uint32_t rows[3]; } compat_console_native_frame;
typedef struct {
    uint32_t version, generation, sequence, operation, bytes;
    compat_console_io_state state;
    uint32_t reserved;
    uint8_t *data;
} compat_console_io_request;
typedef struct {
    uint32_t version, generation, sequence, result, error;
    compat_console_io_state state;
    uint32_t bytes, reserved, padding;
    uint8_t *data;
} compat_console_io_reply;
#define COMPAT_CONSOLE_IO_REQUEST_HEADER_BYTES ((uint32_t)offsetof(compat_console_io_request,data))
#define COMPAT_CONSOLE_IO_REPLY_HEADER_BYTES ((uint32_t)offsetof(compat_console_io_reply,data))
typedef char compat_console_verify_wire_v41[COMPAT_CONSOLE_IO_REQUEST_HEADER_BYTES==96 && COMPAT_CONSOLE_IO_REPLY_HEADER_BYTES==104 &&
    sizeof(compat_console_io_input)==20 && sizeof(compat_console_frame_mouse_input)==16 && sizeof(compat_console_dos_snapshot)<=COMPAT_CONSOLE_IO_TILE_BYTES && COMPAT_CONSOLE_IO_DOS_SNAPSHOT==50 ? 1:-1];
