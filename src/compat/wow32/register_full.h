
#include "creator_wait.h"
#include "owner.h"
LONG NTAPI RegisterWowExec(HWND);
static LONG NTAPI register_full(HWND window)
{
    if(window){
        window=native_window(window);
        if(!window)return (LONG)0xc0000008;
    }
    return RegisterWowExec(window);
}
#define RegisterWowExec(window) register_full(window)
