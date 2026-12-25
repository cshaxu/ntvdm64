#pragma once
#include <stdint.h>
enum { COMPAT_CONSOLE_VIDEO_DIB, COMPAT_CONSOLE_VIDEO_TEXT_FRAME, COMPAT_CONSOLE_VIDEO_TEXT_CONFIGURATION, COMPAT_CONSOLE_VIDEO_NATIVE, COMPAT_CONSOLE_VIDEO_SNAPSHOT };
enum { COMPAT_CONSOLE_TEXT_UNDERLINE=1, COMPAT_CONSOLE_TEXT_STYLE_MASK=1 };
typedef struct { uint32_t width, height, stride, depth, bytes, palette[256], kind; } compat_console_video_description;
typedef struct {
    uint32_t font_height, attribute_font_select;
    int32_t cursor_column, cursor_row, cursor_start, cursor_height, cursor_start1, cursor_height1;
    uint32_t cursor_visible;
    uint8_t fonts[2][256][32];
} compat_console_text_style;
typedef struct { compat_console_text_style style; uint32_t palette[16]; } compat_console_text_configuration;
