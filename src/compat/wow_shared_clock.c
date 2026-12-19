#include "compat/include/wow_shared_clock.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static void CALLBACK clock_publisher(PTP_CALLBACK_INSTANCE instance, void *context, PTP_TIMER timer)
{
    compat_wow_shared_clock *clock = context;
    LONG before = (LONG)clock->page[0];
    (void)instance;
    (void)timer;
    /* Do not overwrite a newer tick if two pool callbacks overlap. */
    InterlockedCompareExchange((volatile LONG *)clock->page, (LONG)GetTickCount(), before);
    clock->page[1] = 0x01000000u;
}

int compat_wow_shared_clock_allocate(compat_wow_shared_clock *clock)
{
    if (!clock || clock->page || clock->timer) return 0;
    clock->page = VirtualAlloc(NULL, COMPAT_WOW_CLOCK_PAGE_BYTES,
        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!clock->page) return 0;
    clock->page[0] = GetTickCount();
    clock->page[1] = 0x01000000u;
    return 1;
}

int compat_wow_shared_clock_start(compat_wow_shared_clock *clock)
{
    FILETIME due = { (DWORD)-100000, MAXDWORD };
    if (!clock || !clock->page || clock->timer) return 0;
    clock->timer = CreateThreadpoolTimer(clock_publisher, clock, NULL);
    if (!clock->timer) return 0;
    SetThreadpoolTimer(clock->timer, &due, 10u, 0);
    return 1;
}

void compat_wow_shared_clock_stop(compat_wow_shared_clock *clock)
{
    if (!clock->timer) return;
    SetThreadpoolTimer(clock->timer, NULL, 0, 0);
    WaitForThreadpoolTimerCallbacks(clock->timer, TRUE);
}

void compat_wow_shared_clock_dispose(compat_wow_shared_clock *clock)
{
    compat_wow_shared_clock_stop(clock);
    if (clock->timer) CloseThreadpoolTimer(clock->timer);
    if (clock->page) VirtualFree((void *)clock->page, 0u, MEM_RELEASE);
    ZeroMemory(clock, sizeof(*clock));
}
