#pragma once
#include <windows.h>
#include <stdint.h>
#include "compat/include/console_services.h"
#include "kvm/types/event_interface.h"

typedef struct { console_io_input wire; uint64_t source; } input_item;
typedef struct input_log input_log;
typedef struct {
    input_item *fifo;
    DWORD start,count,capacity;
    uint64_t source,serial;
    input_log *log;
    HKL layout;
    DWORD buttons,blocked,controls;
    COORD point;
    WORD width,height;
    BOOL attached,inside,point_valid;
    BYTE physical[512];
} frontend_input;

/* Snapshot on the Window thread, never on a later worker read. */
static inline DWORD input_native_controls(void)
{
    static const BYTE vk[]={VK_RMENU,VK_LMENU,VK_RCONTROL,VK_LCONTROL,VK_SHIFT,VK_NUMLOCK,VK_SCROLL,VK_CAPITAL};
    DWORD state=0;
    for(unsigned i=0;i<ARRAYSIZE(vk);++i)
        if(GetKeyState(vk[i])&(i<5 ? 0x8000 : 1))state|=1u<<i;
    return state;
}
