
#include "creator_wait.h"
#include "owner.h"
LONG NTAPI RegisterWowExec(HWND);
static LONG NTAPI register_full(HWND w) {
    if(w && !(w=native_window(w)))return (LONG)0xc0000008;
    return RegisterWowExec(w);
}
#define RegisterWowExec(w) register_full(w)
