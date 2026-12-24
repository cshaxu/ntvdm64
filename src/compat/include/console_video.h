#pragma once
#include <stdint.h>
enum { CONSOLE_VIDEO_DIB, CONSOLE_VIDEO_TEXT_FRAME, CONSOLE_VIDEO_TEXT_CONFIGURATION, CONSOLE_VIDEO_NATIVE, CONSOLE_VIDEO_SNAPSHOT };
enum { CONSOLE_TEXT_UNDERLINE=1, CONSOLE_TEXT_STYLE_MASK=1 };
typedef struct { uint32_t width, height, stride, depth, bytes, palette[256], kind; } console_video_description;
typedef struct {
    uint32_t font_height, attribute_font_select;
    int32_t cursor_column, cursor_row, cursor_start, cursor_height, cursor_start1, cursor_height1;
    uint32_t cursor_visible;
    uint8_t fonts[2][256][32];
} console_text_style;
typedef struct { console_text_style style; uint32_t palette[16]; } console_text_configuration;
