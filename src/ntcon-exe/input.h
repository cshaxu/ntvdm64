#pragma once
#include <windows.h>
#include <stdint.h>
#include "kvm/types/event_interface.h"
#include "compat/include/console_services.h"

typedef struct { console_io_input wire; uint64_t source; } input_item;
typedef struct input_log {
    struct input_log *next;
    uint64_t source;
    console_io_input *keys;
    DWORD used,allocated,saved;
} input_log;

typedef struct {
    input_log *log;
    input_item *fifo;
    DWORD start,count,capacity;
    uint64_t serial,source;
    BOOL attached,inside,point_valid;
    COORD point;
    DWORD controls,blocked,buttons;
    WORD width,height;
    HKL layout;
    BYTE physical[512]; /* up, held by reader, held before attach */
} frontend_input;

static inline DWORD input_native_controls(void)
{
    static const BYTE keys[]={VK_RMENU,VK_LMENU,VK_RCONTROL,VK_LCONTROL,VK_SHIFT,VK_NUMLOCK,VK_SCROLL,VK_CAPITAL};
    DWORD bits=0;
    for(unsigned i=0;i<ARRAYSIZE(keys);i++)
        if(GetKeyState(keys[i])&(i<5?0x8000:1))bits|=1u<<i;
    return bits;
}
