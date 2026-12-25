
#include "creator_wait_interface.h"
#include "owner_interface.h"
LONG NTAPI RegisterWowExec(HWND);
static LONG NTAPI compat_wow_register_full(HWND w) {
    if(w && !(w=compat_wow_native_window(w)))return (LONG)0xc0000008;
    return RegisterWowExec(w);
}
#define RegisterWowExec(w) compat_wow_register_full(w)
