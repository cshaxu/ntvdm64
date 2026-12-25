#pragma once
#include <stdint.h>
#define COMPAT_CONSOLE_INPUT_FRAME_MOUSE 0x8003u
enum {CONSOLE_MOUSE_ENTER=1,COMPAT_CONSOLE_MOUSE_MOVE,CONSOLE_MOUSE_LEAVE,COMPAT_CONSOLE_MOUSE_DOUBLE,COMPAT_CONSOLE_MOUSE_WHEEL};
typedef struct {
    int32_t dx, dy;
    uint16_t width, height, control;
    uint8_t buttons, action;
} compat_console_frame_mouse_input;
static inline int compat_console_frame_mouse_input_valid(const compat_console_frame_mouse_input *event)
{
    if(!event || event->buttons>31 || event->control>=512)return 0;
    int idle=!event->buttons && !event->dx && !event->dy;
    if(event->action==CONSOLE_MOUSE_LEAVE)return idle && !event->height && !event->width;
    if(!event->height || !event->width)return 0;
    /* A wheel record carries one signed Win32 delta, never pointer motion. */
    if(event->action==COMPAT_CONSOLE_MOUSE_WHEEL)
        return (!event->dx != !event->dy) && event->dx==(int16_t)event->dx && event->dy==(int16_t)event->dy;
    if(event->action==COMPAT_CONSOLE_MOUSE_DOUBLE)return event->buttons!=0;
    return event->action==COMPAT_CONSOLE_MOUSE_MOVE || (idle && event->action==CONSOLE_MOUSE_ENTER);
}
