#pragma once
#include <windows.h>
#include <stdint.h>

typedef struct {
    volatile DWORD *page;
    PTP_TIMER timer;
} compat_wow_shared_clock;

static void CALLBACK wow_tick(PTP_CALLBACK_INSTANCE instance,void *context,PTP_TIMER timer)
{
    volatile LONG *page=context;
    (void)instance;(void)timer;
    InterlockedExchange(page+1,1<<24);
    InterlockedExchange(page,(LONG)GetTickCount());
}

static inline BOOL compat_wow_shared_clock_allocate(compat_wow_shared_clock *clock)
{
    if(clock->page)return FALSE;
    clock->page=VirtualAlloc(NULL,4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    if(!clock->page)return FALSE;
    wow_tick(NULL,(void *)clock->page,NULL);
    return TRUE;
}
static inline BOOL compat_wow_shared_clock_start(compat_wow_shared_clock *clock)
{
    FILETIME due={0};
    if(!clock->page||clock->timer)return FALSE;
    clock->timer=CreateThreadpoolTimer(wow_tick,(void *)clock->page,NULL);
    if(!clock->timer)return FALSE;
    SetThreadpoolTimer(clock->timer,&due,16,0);
    return TRUE;
}
static inline void compat_wow_shared_clock_stop(compat_wow_shared_clock *clock)
{
    if(!clock->timer)return;
    SetThreadpoolTimer(clock->timer,NULL,0,0);
    WaitForThreadpoolTimerCallbacks(clock->timer,TRUE);
}
static inline void compat_wow_shared_clock_dispose(compat_wow_shared_clock *clock)
{
    if(clock->timer){
        if(IsThreadpoolTimerSet(clock->timer))compat_wow_shared_clock_stop(clock);
        CloseThreadpoolTimer(clock->timer);
    }
    if(clock->page)VirtualFree((void *)clock->page,0,MEM_RELEASE);
    *clock=(compat_wow_shared_clock){0};
}
