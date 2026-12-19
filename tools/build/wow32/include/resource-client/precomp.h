/* One compile environment for the retained resource and dialog algorithms. */
#include "control-client/precomp.h"
#include "non-mvdm/windows/core/w32inc/newres.h"
#include "wow_bitmap_bindings.h"
#ifndef WOW_BITMAP_FIXTURE_BINDINGS
#include "wow_menu_resource_bindings.h"
#define WCSToMB(text, count, output, capacity, allocate) \
    WCSToMBEx(0, text, count, output, capacity, allocate)
#endif
