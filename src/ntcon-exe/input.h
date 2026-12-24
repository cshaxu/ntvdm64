#pragma once
#include <windows.h>
#include <stdint.h>
#include "kvm/types/event_interface.h"
#include "compat/include/console_services.h"

typedef struct {
    console_io_input *fifo;
    DWORD start,count,capacity;
    console_io_input held[768]; /* scan, extended scan, or scanless virtual key */
    DWORD pressed,locks;
    BOOL reset;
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
    BYTE state[256];
    if(!GetKeyboardState(state))return 0;
    DWORD bits=0;
    for(unsigned i=0;i<ARRAYSIZE(keys);i++)
        if(state[keys[i]]&(i<5?0x80:1))bits|=1u<<i;
    return bits;
}
