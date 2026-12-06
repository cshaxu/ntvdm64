#include <windows.h>
#include <stdio.h>
static HANDLE counted;
static unsigned signals;
static BOOL tracked_set(HANDLE h) { if(h==counted)++signals;return SetEvent(h); }
#define SetEvent tracked_set
#include "../../src/compat/publication.c"
#undef SetEvent
static HANDLE done;
static LONG sends;
static DWORD send_value(void *c,const void *p,SIZE_T n) {
    (void)c;(void)p;if(n!=4)return ERROR_INVALID_DATA;
    if(InterlockedIncrement(&sends)==2)SetEvent(done);return 0;
}
static DWORD capture(void *c,void **p,SIZE_T *n) {
    (void)c;*p=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,4);*n=4;
    return *p ? 0 : ERROR_NOT_ENOUGH_MEMORY;
}
int main(void) {
    HANDLE stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    worker_base_publication *p=worker_base_publication_create(send_value,NULL,stop);
    LARGE_INTEGER a,b,f;unsigned i;BOOL queued;DWORD value=7;
    if(!p || worker_base_publication_set_capture(p,capture,NULL))return 1;
    done=CreateEventW(NULL,TRUE,FALSE,NULL);counted=p->changed;
    if(worker_base_publication_active(p,TRUE))return 2;
    /* Hold consumer at the real lock: exactly one dirty epoch, no timing race. */
    EnterCriticalSection(&p->lock);signals=0;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&a);
    for(i=0;i<1000000;++i)if(worker_base_publication_signal(p))return 3;
    QueryPerformanceCounter(&b);
    printf("signals=%u calls=1000000 ms=%.6f\n",signals,1000.0*(b.QuadPart-a.QuadPart)/f.QuadPart);
    if(signals!=1)return 6;
    if(worker_base_publication_offer(p,&value,4,&queued) || !queued)return 4;
    LeaveCriticalSection(&p->lock);
    /* Both accepted inputs must make progress without another producer call. */
    i=WaitForSingleObject(done,1000)==WAIT_OBJECT_0;
    printf("mixed_inputs_delivered=%u sends=%ld\n",i,sends);
    worker_base_publication_active(p,FALSE);
    worker_base_publication_destroy(p);CloseHandle(done);CloseHandle(stop);
    return i ? 0 : 5;
}
