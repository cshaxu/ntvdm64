#include "compat/include/publication.h"
#include <string.h>
struct worker_base_publication {
    CRITICAL_SECTION lock;
    HANDLE thread,stop,shutdown,changed,idle;
    BOOL active,dirty;
    DWORD failure;
    publish_fn send;
    worker_base_publication_capture_fn capture;
    void *ctx,*source,*pending;
    SIZE_T bytes;
};
typedef worker_base_publication Publisher;
static void signal_change(Publisher *p)
{
    ResetEvent(p->idle);SetEvent(p->changed);
}
static DWORD WINAPI work(void *raw)
{
    Publisher *p=raw;
    HANDLE events[]={p->stop,p->shutdown,p->changed};
    LARGE_INTEGER now,freq;LONGLONG deadline=0;
    QueryPerformanceFrequency(&freq);
    DWORD delay=INFINITE;
    for(;;){
        DWORD rc=WaitForMultipleObjects(3,events,FALSE,delay);
        if(rc!=WAIT_TIMEOUT && rc!=WAIT_OBJECT_0+2)break;
        EnterCriticalSection(&p->lock);
        if(!p->pending && !p->dirty){SetEvent(p->idle);LeaveCriticalSection(&p->lock);delay=INFINITE;continue;}
        QueryPerformanceCounter(&now);
        if(p->active && now.QuadPart<deadline){
            delay=(DWORD)(1+(deadline-now.QuadPart)*1000/freq.QuadPart);
            LeaveCriticalSection(&p->lock);continue;
        }
        void *data=p->pending;SIZE_T n=p->bytes;DWORD err=0;
        worker_base_publication_capture_fn grab=p->capture;void *source=p->source;
        if(data)p->pending=NULL;else p->dirty=FALSE;
        LeaveCriticalSection(&p->lock);
        if(!data)err=grab(source,&data,&n);
        if(!err && data)err=p->send(p->ctx,data,n);
        if(data)HeapFree(GetProcessHeap(),0,data);
        QueryPerformanceCounter(&now);deadline=now.QuadPart+freq.QuadPart/50;
        EnterCriticalSection(&p->lock);
        if(err)p->failure=err;
        delay=!err && (p->dirty || p->pending)?0:INFINITE;
        if(delay==INFINITE)SetEvent(p->idle);
        LeaveCriticalSection(&p->lock);
        if(err)return err;
    }
    return ERROR_OPERATION_ABORTED;
}
void worker_base_publication_destroy(Publisher *p)
{
    if(!p)return;
    if(p->thread && (!SetEvent(p->stop) || WaitForSingleObject(p->thread,INFINITE)!=WAIT_OBJECT_0))
        RaiseFailFastException(NULL,NULL,0);
    HANDLE events[]={p->thread,p->stop,p->changed,p->idle};
    for(int i=0;i<4;i++)if(events[i])CloseHandle(events[i]);
    if(p->pending)HeapFree(GetProcessHeap(),0,p->pending);
    DeleteCriticalSection(&p->lock);HeapFree(GetProcessHeap(),0,p);
}
Publisher *worker_base_publication_create(publish_fn send,void *ctx,HANDLE shutdown)
{
    if(!send || !shutdown){SetLastError(ERROR_INVALID_PARAMETER);return NULL;}
    Publisher *p=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*p));
    if(!p){SetLastError(ERROR_OUTOFMEMORY);return NULL;}
    InitializeCriticalSection(&p->lock);
    p->ctx=ctx;p->send=send;p->shutdown=shutdown;
    if(!(p->stop=CreateEventW(NULL,TRUE,FALSE,NULL)) || !(p->idle=CreateEventW(NULL,TRUE,TRUE,NULL)) ||
       !(p->changed=CreateEventW(NULL,FALSE,FALSE,NULL)) || !(p->thread=CreateThread(NULL,0,work,p,0,NULL))){
        DWORD error=GetLastError();worker_base_publication_destroy(p);SetLastError(error);return NULL;
    }
    return p;
}
DWORD worker_base_publication_active(Publisher *p,BOOL on)
{
    if(!p)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&p->lock);p->active=on;
    if(!on)SetEvent(p->changed);
    LeaveCriticalSection(&p->lock);
    if(!on){
        HANDLE events[]={p->idle,p->thread,p->shutdown};
        if(WaitForMultipleObjects(3,events,FALSE,INFINITE)!=WAIT_OBJECT_0 && !p->failure)return ERROR_OPERATION_ABORTED;
    }
    return p->failure;
}
DWORD worker_base_publication_set_capture(Publisher *p,worker_base_publication_capture_fn fn,void *source)
{
    if(!p)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&p->lock);p->capture=fn;p->source=source;
    if(!fn)p->dirty=FALSE;
    LeaveCriticalSection(&p->lock);return 0;
}
DWORD worker_base_publication_signal(Publisher *p)
{
    if(!p)return 0;
    EnterCriticalSection(&p->lock);
    if(p->active && !p->failure && p->capture && !p->dirty){p->dirty=TRUE;signal_change(p);}
    DWORD error=p->failure;LeaveCriticalSection(&p->lock);return error;
}
DWORD worker_base_publication_submit(Publisher *p,void *data,SIZE_T n,BOOL owned)
{
    DWORD error=ERROR_INVALID_PARAMETER;
    void *packet=owned?data:NULL;
    if(p && data && n){
        EnterCriticalSection(&p->lock);
        error=p->failure;
        BOOL queue=p->active;
        if(!error && queue){
            if(!owned){
                packet=HeapAlloc(GetProcessHeap(),0,n);
                if(packet)memcpy(packet,data,n);
                else error=ERROR_OUTOFMEMORY;
            }
            if(packet){
                void *old=p->pending;
                p->pending=packet;p->bytes=n;packet=old;
                signal_change(p);
            }
        }
        LeaveCriticalSection(&p->lock);
        if(!error && !queue)error=p->send(p->ctx,data,n);
    }
    if(packet)HeapFree(GetProcessHeap(),0,packet);
    return error;
}
