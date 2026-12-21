#pragma once
#include <stdint.h>
#define CONSOLE_INPUT_FRAME_MOUSE 0x8003u
enum {CONSOLE_MOUSE_ENTER=1,CONSOLE_MOUSE_MOVE,CONSOLE_MOUSE_LEAVE};
typedef struct {
    int32_t dx, dy;
    uint16_t width, height, control;
    uint8_t buttons, action;
} console_frame_mouse_input;
static inline int console_frame_mouse_input_valid(const console_frame_mouse_input *m)
{
    if (!m || m->control>511 || m->buttons>3) return 0;
    if (m->action==CONSOLE_MOUSE_LEAVE)
        return !(m->width || m->height || m->buttons || m->dx || m->dy);
    return m->width && m->height && (m->action==CONSOLE_MOUSE_MOVE ||
        (m->action==CONSOLE_MOUSE_ENTER && !m->dx && !m->dy && !m->buttons));
}
