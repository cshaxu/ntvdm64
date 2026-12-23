#include "compat/include/publication.h"
struct worker_base_publication {
    CRITICAL_SECTION lock;
    HANDLE stop,shutdown,changed,idle,thread;
    publish_fn output;
    worker_base_publication_capture_fn capture;
    void *destination,*source,*pending;
    SIZE_T length;
    BOOL active,dirty;
    DWORD failure;
};
typedef worker_base_publication Publisher;
static void signal_change(Publisher *owner){
    ResetEvent(owner->idle);
    SetEvent(owner->changed);
}
static DWORD WINAPI publish_loop(void *context){
    Publisher *p=context;
    HANDLE wait[]={p->stop,p->shutdown,p->changed};
    LARGE_INTEGER now,hz;
    QueryPerformanceFrequency(&hz);
    LONGLONG earliest=0;
    DWORD timeout=INFINITE;
    for(;;){
        DWORD result=WaitForMultipleObjects(3,wait,FALSE,timeout);
        if(result!=WAIT_OBJECT_0+2 && result!=WAIT_TIMEOUT)return ERROR_OPERATION_ABORTED;
        EnterCriticalSection(&p->lock);
        QueryPerformanceCounter(&now);
        LONGLONG delay=earliest-now.QuadPart;
        if(!p->dirty && !p->pending){
            SetEvent(p->idle);timeout=INFINITE;
        }else if(p->active && delay>0){
            timeout=1+(DWORD)(1000*delay/hz.QuadPart);
        }else{
            void *packet=p->pending,*source=p->source;
            SIZE_T length=p->length;
            worker_base_publication_capture_fn capture=p->capture;
            p->pending=NULL;
            if(!packet)p->dirty=FALSE;
            LeaveCriticalSection(&p->lock);
            DWORD status=packet?0:capture(source,&packet,&length);
            if(packet){
                if(!status)status=p->output(p->destination,packet,length);
                HeapFree(GetProcessHeap(),0,packet);
            }
            QueryPerformanceCounter(&now);
            earliest=now.QuadPart+hz.QuadPart/50;
            EnterCriticalSection(&p->lock);
            p->failure=status;
            timeout=!status && (p->pending || p->dirty)?0:INFINITE;
            if(timeout==INFINITE)SetEvent(p->idle);
            if(status){LeaveCriticalSection(&p->lock);return status;}
        }
        LeaveCriticalSection(&p->lock);
    }
}
void worker_base_publication_destroy(Publisher *owner){
    if(!owner)return;
    if(owner->thread){
        if(!SetEvent(owner->stop) || WaitForSingleObject(owner->thread,INFINITE)!=WAIT_OBJECT_0)
            RaiseFailFastException(NULL,NULL,0);
        CloseHandle(owner->thread);
    }
    if(owner->changed)CloseHandle(owner->changed);
    if(owner->idle)CloseHandle(owner->idle);
    if(owner->stop)CloseHandle(owner->stop);
    DeleteCriticalSection(&owner->lock);
    if(owner->pending)HeapFree(GetProcessHeap(),0,owner->pending);
    HeapFree(GetProcessHeap(),0,owner);
}
Publisher *worker_base_publication_create(publish_fn output,void *destination,HANDLE shutdown){
    if(!output || !shutdown){SetLastError(ERROR_INVALID_PARAMETER);return NULL;}
    Publisher *p=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof *p);
    if(!p){SetLastError(ERROR_OUTOFMEMORY);return NULL;}
    InitializeCriticalSection(&p->lock);
    p->output=output;p->destination=destination;p->shutdown=shutdown;
    p->stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(p->stop)p->idle=CreateEventW(NULL,TRUE,TRUE,NULL);
    if(p->idle)p->changed=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(p->changed)p->thread=CreateThread(NULL,0,publish_loop,p,0,NULL);
    if(p->thread)return p;
    DWORD status=GetLastError();
    worker_base_publication_destroy(p);
    SetLastError(status);return NULL;
}
DWORD worker_base_publication_set_capture(Publisher *p,worker_base_publication_capture_fn capture,void *context){
    if(!p)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&p->lock);
    p->source=context;p->capture=capture;
    if(!capture)p->dirty=FALSE;
    LeaveCriticalSection(&p->lock);
    return 0;
}
DWORD worker_base_publication_active(Publisher *p,BOOL enabled){
    if(!p)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&p->lock);
    p->active=enabled;
    if(!enabled)SetEvent(p->changed);
    LeaveCriticalSection(&p->lock);
    if(enabled)return p->failure;
    HANDLE wait[]={p->idle,p->thread,p->shutdown};
    DWORD result=WaitForMultipleObjects(3,wait,FALSE,INFINITE);
    return result==WAIT_OBJECT_0 || p->failure?p->failure:ERROR_OPERATION_ABORTED;
}
DWORD worker_base_publication_signal(Publisher *p){
    if(!p)return 0;
    EnterCriticalSection(&p->lock);
    DWORD status=p->failure;
    if(!status && p->capture && !p->dirty && p->active){p->dirty=TRUE;signal_change(p);}
    LeaveCriticalSection(&p->lock);
    return status;
}
DWORD worker_base_publication_submit(Publisher *p,void *frame,SIZE_T length,BOOL owned){
    void *release=owned?frame:NULL;
    DWORD status=ERROR_INVALID_PARAMETER;
    if(p && length && frame){
        EnterCriticalSection(&p->lock);
        BOOL async=p->active;
        status=p->failure;
        if(async && !status){
            void *copy=owned?frame:HeapAlloc(GetProcessHeap(),0,length);
            if(!copy)status=ERROR_OUTOFMEMORY;
            else{
                if(!owned)memcpy(copy,frame,length);
                release=p->pending;p->pending=copy;p->length=length;
                signal_change(p);
            }
        }
        LeaveCriticalSection(&p->lock);
        if(!async && !status)status=p->output(p->destination,frame,length);
    }
    if(release)HeapFree(GetProcessHeap(),0,release);
    return status;
}
