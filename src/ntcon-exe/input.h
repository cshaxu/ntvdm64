#pragma once
#include <windows.h>
#include <stdint.h>
#include "kvm/types/event_interface.h"
#include "compat/console/console_services_interface.h"

typedef struct { WORD vk,scan,character,control; } input_press;
typedef struct {
    compat_console_io_input *fifo;
    DWORD start,count,capacity;
    input_press held[768]; /* scan, extended scan, or scanless virtual key */
    WORD pressed,next,locks;
    BOOL reset;
    BOOL attached,inside,point_valid;
    COORD point;
    DWORD controls,blocked,buttons;
    WORD width,height;
    HKL layout;
    BYTE physical[512]; /* up, held by reader, held before attach */
} frontend_input;
