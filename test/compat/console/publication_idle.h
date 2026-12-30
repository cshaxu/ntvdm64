#pragma once
#include "../../../src/compat/console/publication.c"

/* The delivery callback runs before the consumer declares itself idle.
 * Wait for that transition, then wake the real consumer with no payload.
 * Its second idle signal proves a full empty pass even on a fresh publisher
 * whose idle event starts signalled. No producer runs during this fence. */
static BOOL compat_console_test_quiet(compat_console_publisher *p, HANDLE receipt)
{
    if (WaitForSingleObject(p->idle, 5000) != WAIT_OBJECT_0) return FALSE;
    EnterCriticalSection(&p->lock);
    BOOL empty = !p->pending && !p->dirty && !p->failure;
    if (empty) compat_console_signal_change(p);
    LeaveCriticalSection(&p->lock);
    return empty && WaitForSingleObject(p->idle, 5000) == WAIT_OBJECT_0 &&
        WaitForSingleObject(p->thread, 0) == WAIT_TIMEOUT &&
        WaitForSingleObject(receipt, 0) == WAIT_TIMEOUT;
}
