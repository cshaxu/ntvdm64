#ifndef COMPAT_IMMUTABLE_BINDING_H
#define COMPAT_IMMUTABLE_BINDING_H

#include <windows.h>

/* Only for complete, immutable, image-lifetime tables supplied by the
 * composing product. No callback discovery, replacement or teardown. */
static __inline BOOL compat_bind_once(PVOID volatile *slot, const void *table)
{
    PVOID previous;
    if (!table) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    previous = InterlockedCompareExchangePointer(slot, (PVOID)table, NULL);
    if (previous && previous != table) {
        SetLastError(ERROR_ALREADY_INITIALIZED);
        return FALSE;
    }
    return TRUE;
}

#endif
