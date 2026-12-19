#ifndef WOW_USER_PROBE_BINDINGS_H
#define WOW_USER_PROBE_BINDINGS_H
#include <windows.h>
/* XP windows/core/ntgdi/gre/gdiplus/usermode.h:31. User-mode reads are
 * protected by the caller's existing SEH, not a kernel address-space probe. */
#define ProbeAndReadUlong(a) (*(ULONG *)(a))
#endif
