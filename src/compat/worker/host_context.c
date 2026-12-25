#include "compat/include/host_context.h"
#include <windows.h>
#include <stdlib.h>
#include <string.h>

typedef compat_host_context compat_worker_host;
static __declspec(thread) struct {
    compat_worker_host *host;
    unsigned hooks;
    uint32_t *exit_code;
    int ending;
} compat_worker_thread;

compat_worker_host *compat_host_context_current(void){return compat_worker_thread.host;}
int compat_worker_host_context_valid(const compat_worker_host *h)
{ return h && h->cleanup_count<=COMPAT_WORKER_HOST_CLEANUP_LIMIT && h->threads.count>=0; }
int compat_host_context_active(const compat_worker_host *h)
{ return compat_worker_host_context_valid(h) && h->state==COMPAT_WORKER_HOST_CONTEXT_ACTIVE; }
uint32_t compat_worker_host_thread_count(const compat_worker_host *h){return h->threads.count;}
int compat_worker_host_thread_is_finishing(void){return compat_worker_thread.ending;}

typedef compat_worker_host_thread_hook_fn compat_worker_hook;
int compat_worker_host_thread_register(compat_worker_host *h,compat_worker_hook start,compat_worker_hook stop,void *data)
{
    if(!h || !start || !stop || h->threads.hook_count>=_countof(h->threads.hooks))return 0;
    if(compat_worker_thread.host==h){
        if(!start(data))return 0;
        compat_worker_thread.hooks++;
    }
    h->threads.hooks[h->threads.hook_count++]=(compat_worker_host_hook){start,stop,data};
    return 1;
}
int compat_worker_host_thread_unregister(compat_worker_host *h,compat_worker_hook start,compat_worker_hook stop,void *data)
{
    if(!h || !h->threads.hook_count)return 0;
    unsigned i=h->threads.hook_count-1;
    compat_worker_host_hook *item=&h->threads.hooks[i];
    if(item->arg!=data || item->bind!=start || item->unbind!=stop)return 0;
    if(compat_worker_thread.host==h && compat_worker_thread.hooks==i+1)compat_worker_thread.hooks=i;
    h->threads.hook_count=i;
    return 1;
}
int compat_worker_host_thread_unbind(compat_worker_host *h)
{
    if(!h || compat_worker_thread.exit_code || h!=compat_worker_thread.host)return 0;
    while(compat_worker_thread.hooks){
        compat_worker_host_hook *item=&h->threads.hooks[compat_worker_thread.hooks-1];
        if(!item->unbind(item->arg))return 0;
        compat_worker_thread.hooks--;
    }
    compat_worker_thread.host=NULL;
    InterlockedDecrement(&h->threads.count);
    return 1;
}
int compat_worker_host_thread_finish(compat_worker_host *h)
{
    compat_worker_thread.ending=1;
    __try {return compat_worker_host_thread_unbind(h);}
    __finally {compat_worker_thread.ending=0;}
}
int compat_worker_host_thread_bind(compat_worker_host *h,uint32_t id,const char *label)
{
    if(!h || compat_worker_thread.host || id>COMPAT_WORKER_HOST_THREAD_ORIGINAL_WORKER)return 0;
    if(!compat_host_context_active(h) && (id || h->state!=COMPAT_WORKER_HOST_CONTEXT_READY))return 0;
    compat_worker_thread.host=h;
    (void)label;
    InterlockedIncrement(&h->threads.count);
    for(;compat_worker_thread.hooks<h->threads.hook_count;compat_worker_thread.hooks++){
        compat_worker_host_hook *item=&h->threads.hooks[compat_worker_thread.hooks];
        if(item->bind(item->arg))continue;
        compat_worker_host_thread_unbind(h);
        return 0;
    }
    return 1;
}
int compat_worker_host_escape_arm(compat_worker_host *h,jmp_buf *jump,uint32_t *code)
{
    if(h!=compat_worker_thread.host || !code || !jump || !compat_host_context_active(h))return 0;
    if(InterlockedCompareExchangePointer((PVOID volatile *)&h->escape_stack,jump,NULL))return 0;
    compat_worker_thread.exit_code=code;
    return 1;
}
void compat_worker_host_escape_disarm(compat_worker_host *h)
{
    if(!compat_worker_thread.exit_code || compat_worker_thread.host!=h)return;
    compat_worker_thread.exit_code=NULL;
    InterlockedExchangePointer((PVOID volatile *)&h->escape_stack,NULL);
}
int compat_worker_host_escape_terminate_current(uint32_t code)
{
    compat_worker_host *h=compat_worker_thread.host;
    if(!compat_worker_thread.exit_code || !compat_host_context_active(h))return 0;
    *compat_worker_thread.exit_code=code;
    h->state=COMPAT_WORKER_HOST_CONTEXT_COMPLETED;
    longjmp(*h->escape_stack,1);
}
int compat_worker_host_context_register(compat_worker_host *h,void (*fn)(void *),void *data)
{
    if(!fn || !compat_host_context_active(h))return 0;
    compat_worker_host_release *end=h->cleanup+h->cleanup_count;
    for(compat_worker_host_release *r=h->cleanup;r!=end;r++)
        if(data==r->arg && fn==r->release)return 1;
    if(h->cleanup_count==COMPAT_WORKER_HOST_CLEANUP_LIMIT)return 0;
    *end=(compat_worker_host_release){fn,data};
    h->cleanup_count++;
    return 1;
}
void compat_worker_host_context_release_resources(compat_worker_host *h)
{
    while(h->cleanup_count){
        compat_worker_host_release r=h->cleanup[--h->cleanup_count];
        r.release(r.arg);
    }
}
int compat_worker_host_text_acquire_writable(compat_worker_host *h,uint32_t w,uint32_t y,uint32_t unit,uint8_t **data)
{
    if(!data || !w || !y || !unit || w>UINT32_MAX/unit/y || !compat_host_context_active(h))return 0;
    uint32_t n=w*y*unit;
    if(n!=h->bytes){
        BYTE *next=calloc(n,1);
        if(!next)return 0;
        free(h->presentation_text_storage);
        h->presentation_text_storage=next;
        h->bytes=n;
    }
    h->columns=w;
    h->rows=y;
    *data=h->presentation_text_storage;
    return 1;
}
int compat_worker_host_text_describe(const compat_worker_host *h,uint32_t *w,uint32_t *y,uint32_t *size)
{
    if(!h || !h->bytes)return 0;
    if(size)*size=h->bytes;
    if(y)*y=h->rows;
    if(w)*w=h->columns;
    return 1;
}
int compat_worker_host_text_snapshot(const compat_worker_host *h,uint8_t *out,uint32_t n,uint32_t *w,uint32_t *y,uint32_t *size)
{
    if(!out || !h || n<h->bytes || !compat_worker_host_text_describe(h,w,y,size))return 0;
    memcpy(out,h->presentation_text_storage,h->bytes);
    return 1;
}
void compat_worker_host_text_clear(compat_worker_host *h)
{
    free(h->presentation_text_storage);
    h->presentation_text_storage=NULL;
    h->bytes=h->rows=h->columns=0;
}
void compat_worker_host_context_dispose(compat_worker_host *h)
{
    compat_worker_host_context_release_resources(h);
    compat_worker_host_text_clear(h);
}
