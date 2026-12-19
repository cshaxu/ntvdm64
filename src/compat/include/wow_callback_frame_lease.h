#ifndef WOW_CALLBACK_FRAME_LEASE_H
#define WOW_CALLBACK_FRAME_LEASE_H

#include <stdint.h>

/* ADAPTER-WOW-099: only the abandoned call's control continuation, never a
 * complete CPU/device snapshot. Storage belongs to the native call frame. */
typedef struct wow_callback_control {
    uint16_t cs, ip;
    int32_t pe, vm, cpl;
} wow_callback_control;
void __cdecl wow_callback_control_capture(wow_callback_control *control);
/* Zero means terminal worker abandonment: do not touch even the old TD.
 * An active but impossible restoration fails through the existing boundary. */
int __cdecl wow_callback_control_restore(const wow_callback_control *control,
    uint32_t caller_stack);

#endif
