#include "input_watch_interface.h"

struct worker_base_input_watch {
    compat_console_input_readiness readiness;
    HANDLE console,worker,task,stop,thread,source;
    BOOL changed;
    worker_base_input_ready_fn ready,task_close;
    worker_base_input_shutdown_fn console_close,worker_close;
    worker_base_input_failure_fn failed;
    void *context;
};

/* Bind owns one pending duplicate. Only the waiter retires its active one. */
DWORD worker_base_input_watch_bind(worker_base_input_watch *w,HANDLE source)
{
    HANDLE next=NULL;
    if(!w)return ERROR_INVALID_PARAMETER;
    if(source && !DuplicateHandle(GetCurrentProcess(),source,GetCurrentProcess(),
        &next,SYNCHRONIZE,FALSE,0))return GetLastError();
    compat_console_input_readiness *r=&w->readiness;
    EnterCriticalSection(&r->lock);
    DWORD error=r->error;
    if(!error) {
        HANDLE old=w->source;
        w->source=next;next=old;w->changed=TRUE;
        if(!ResetEvent(r->wake) || !SetEvent(r->rearm))error=GetLastError();
    }
    LeaveCriticalSection(&r->lock);
    if(next)CloseHandle(next);
    return error;
}

static DWORD WINAPI worker_base_input_watch_listen(void *context)
{
    worker_base_input_watch *w=context;
    compat_console_input_readiness *r=&w->readiness;
    HANDLE waits[6]={w->stop,r->rearm},active=NULL;
    DWORD count=2,error=0;
    if(w->console)waits[count++]=w->console;
    if(w->worker)waits[count++]=w->worker;
    if(w->task)waits[count++]=w->task;
    BOOL armed=FALSE;
    while(!error) {
        waits[count]=active;
        DWORD result=WaitForMultipleObjects(count+(armed && active),waits,FALSE,INFINITE);
        if(result==WAIT_FAILED){error=GetLastError();break;}
        /* A terminal instruction may have arrived with a source wake. */
        if(w->console && WaitForSingleObject(w->console,0)==WAIT_OBJECT_0) {
            if(w->console_close)w->console_close(w->context);
            break;
        }
        if(w->worker && WaitForSingleObject(w->worker,0)==WAIT_OBJECT_0) {
            if(w->worker_close)w->worker_close(w->context);
            break;
        }
        if(WaitForSingleObject(w->stop,0)==WAIT_OBJECT_0)break;
        if(result==WAIT_OBJECT_0+1) {
            EnterCriticalSection(&r->lock);
            if(w->changed) {
                if(active)CloseHandle(active);
                active=w->source;w->source=NULL;w->changed=FALSE;
            }
            LeaveCriticalSection(&r->lock);
            armed=TRUE;
        }
        if(w->task && WaitForSingleObject(w->task,0)==WAIT_OBJECT_0) {
            if(w->task_close)error=w->task_close(w->context);
        } else if(result==WAIT_OBJECT_0+count) {
            EnterCriticalSection(&r->lock);
            armed=w->changed;
            if(!armed && !SetEvent(r->wake))error=GetLastError();
            LeaveCriticalSection(&r->lock);
            if(!armed && !error && w->ready)error=w->ready(w->context);
        }
    }
    if(active)CloseHandle(active);
    if(error) {
        EnterCriticalSection(&r->lock);
        r->error=error;SetEvent(r->wake);
        LeaveCriticalSection(&r->lock);
        if(w->failed)w->failed(w->context,error);
    }
    return error;
}

compat_console_input_readiness *worker_base_input_watch_readiness(worker_base_input_watch *w)
{return w ? &w->readiness : NULL;}

void worker_base_input_watch_destroy(worker_base_input_watch *w)
{
    if(!w)return;
    if(w->thread && (!SetEvent(w->stop) || WaitForSingleObject(w->thread,INFINITE)!=WAIT_OBJECT_0))
        RaiseFailFastException(NULL,NULL,0);
    HANDLE owned[]={w->thread,w->source,w->readiness.rearm,w->readiness.wake};
    for(unsigned i=0;i<ARRAYSIZE(owned);++i)if(owned[i])CloseHandle(owned[i]);
    DeleteCriticalSection(&w->readiness.lock);
    HeapFree(GetProcessHeap(),0,w);
}

worker_base_input_watch *worker_base_input_watch_create(HANDLE console,HANDLE worker,HANDLE task,HANDLE stop,
    worker_base_input_ready_fn ready,worker_base_input_shutdown_fn console_close,
    worker_base_input_shutdown_fn worker_close,worker_base_input_ready_fn task_close,
    worker_base_input_failure_fn failed,void *context)
{
    if(!stop){SetLastError(ERROR_INVALID_PARAMETER);return NULL;}
    worker_base_input_watch *w=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*w));
    if(!w){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    w->console=console;w->worker=worker;w->task=task;w->stop=stop;
    w->ready=ready;w->task_close=task_close;w->failed=failed;w->context=context;
    w->console_close=console_close;w->worker_close=worker_close;
    InitializeCriticalSection(&w->readiness.lock);
    w->readiness.rearm=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(w->readiness.rearm)w->readiness.wake=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(w->readiness.wake)w->thread=CreateThread(NULL,0,worker_base_input_watch_listen,w,0,NULL);
    if(w->thread)return w;
    DWORD error=GetLastError();
    worker_base_input_watch_destroy(w);
    SetLastError(error);
    return NULL;
}
