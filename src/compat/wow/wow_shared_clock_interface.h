#pragma once
#include <windows.h>
#include <stdint.h>

typedef struct {
    volatile DWORD *page;
    PTP_TIMER timer;
} compat_wow_shared_clock;
static void CALLBACK compat_wow_tick(PTP_CALLBACK_INSTANCE caller,void *data,PTP_TIMER timer) {
    volatile LONG *words=data;
    (void)caller;(void)timer;
    InterlockedExchange(&words[1],0x1000000);
    InterlockedExchange(words,GetTickCount());
}
static inline BOOL compat_wow_shared_clock_allocate(compat_wow_shared_clock *c) {
    if(c->page)return FALSE;
    void *p=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!p)return FALSE;
    compat_wow_tick(NULL,p,NULL);
    c->page=p;
    return TRUE;
}
static inline BOOL compat_wow_shared_clock_start(compat_wow_shared_clock *c) {
    if(c->timer || !c->page)return FALSE;
    FILETIME now={0};
    c->timer=CreateThreadpoolTimer(compat_wow_tick,(PVOID)c->page,NULL);
    if(c->timer)SetThreadpoolTimer(c->timer,&now,16,0);
    return c->timer!=NULL;
}
static inline void compat_wow_shared_clock_stop(compat_wow_shared_clock *c) {
    if(c->timer){
        SetThreadpoolTimer(c->timer,NULL,0,0);
        WaitForThreadpoolTimerCallbacks(c->timer,TRUE);
    }
}
static inline void compat_wow_shared_clock_dispose(compat_wow_shared_clock *c) {
    if(c->timer){
        if(IsThreadpoolTimerSet(c->timer))compat_wow_shared_clock_stop(c);
        CloseThreadpoolTimer(c->timer);
        c->timer=NULL;
    }
    if(c->page)VirtualFree((PVOID)c->page,0,MEM_RELEASE);
    c->page=NULL;
}
