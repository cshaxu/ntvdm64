#pragma once
#include <stdint.h>
#define CONSOLE_INPUT_FRAME_MOUSE 0x8003u
enum {CONSOLE_MOUSE_ENTER=1,CONSOLE_MOUSE_MOVE,CONSOLE_MOUSE_LEAVE};
typedef struct {
    int32_t dx, dy;
    uint16_t width, height, control;
    uint8_t buttons, action;
} console_frame_mouse_input;
static inline int console_frame_mouse_input_valid(const console_frame_mouse_input *event)
{
    if(!event || event->buttons>3 || event->control>=512)return 0;
    int idle=!event->buttons && !event->dx && !event->dy;
    if(event->action==CONSOLE_MOUSE_LEAVE)return idle && !event->height && !event->width;
    return event->height && event->width &&
        (event->action==CONSOLE_MOUSE_MOVE || (idle && event->action==CONSOLE_MOUSE_ENTER));
}
