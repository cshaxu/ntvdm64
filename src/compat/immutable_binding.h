#ifndef COMPAT_IMMUTABLE_BINDING_H
#define COMPAT_IMMUTABLE_BINDING_H

#include <windows.h>

/* Publish a fixed table, callback or lock address for the image lifetime.
 * No callback discovery, replacement or teardown. */
static __inline BOOL compat_bind_once_with_conflict(PVOID volatile *slot,
    const void *address, DWORD conflict)
{
    PVOID previous;
    if (!address) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    previous = InterlockedCompareExchangePointer(slot, (PVOID)address, NULL);
    if (previous && previous != address) {
        SetLastError(conflict);
        return FALSE;
    }
    return TRUE;
}

static __inline BOOL compat_bind_once(PVOID volatile *slot, const void *address)
{
    return compat_bind_once_with_conflict(slot, address, ERROR_ALREADY_INITIALIZED);
}

#endif
