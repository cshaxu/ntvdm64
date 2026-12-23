#include "compat/include/host_context.h"
#include <windows.h>
#include <stdlib.h>
#include <string.h>

typedef compat_host_context Host;
static __declspec(thread) struct {
    Host *host;
    unsigned hooks;
    uint32_t *exit_code;
    int ending;
} thread;

Host *compat_host_context_current(void){return thread.host;}
int compat_host_context_valid(const Host *h)
{ return h && h->cleanup_count<=COMPAT_HOST_CLEANUP_LIMIT && h->threads.count>=0; }
int compat_host_context_active(const Host *h)
{ return compat_host_context_valid(h) && h->state==COMPAT_HOST_CONTEXT_ACTIVE; }
uint32_t compat_host_thread_count(const Host *h){return h->threads.count;}
int compat_host_thread_is_finishing(void){return thread.ending;}

typedef compat_host_thread_hook_fn Hook;
int compat_host_thread_register(Host *h,Hook start,Hook stop,void *data)
{
    if(!h || !start || !stop || h->threads.hook_count>=_countof(h->threads.hooks))return 0;
    if(thread.host==h){
        if(!start(data))return 0;
        thread.hooks++;
    }
    h->threads.hooks[h->threads.hook_count++]=(host_hook){start,stop,data};
    return 1;
}
int compat_host_thread_unregister(Host *h,Hook start,Hook stop,void *data)
{
    if(!h || !h->threads.hook_count)return 0;
    unsigned i=h->threads.hook_count-1;
    host_hook *item=&h->threads.hooks[i];
    if(item->arg!=data || item->bind!=start || item->unbind!=stop)return 0;
    if(thread.host==h && thread.hooks==i+1)thread.hooks=i;
    h->threads.hook_count=i;
    return 1;
}
int compat_host_thread_unbind(Host *h)
{
    if(!h || thread.exit_code || h!=thread.host)return 0;
    while(thread.hooks){
        host_hook *item=&h->threads.hooks[thread.hooks-1];
        if(!item->unbind(item->arg))return 0;
        thread.hooks--;
    }
    thread.host=NULL;
    InterlockedDecrement(&h->threads.count);
    return 1;
}
int compat_host_thread_finish(Host *h)
{
    thread.ending=1;
    __try {return compat_host_thread_unbind(h);}
    __finally {thread.ending=0;}
}
int compat_host_thread_bind(Host *h,uint32_t id,const char *label)
{
    if(!h || thread.host || id>COMPAT_HOST_THREAD_ORIGINAL_WORKER)return 0;
    if(!compat_host_context_active(h) && (id || h->state!=COMPAT_HOST_CONTEXT_READY))return 0;
    thread.host=h;
    (void)label;
    InterlockedIncrement(&h->threads.count);
    for(;thread.hooks<h->threads.hook_count;thread.hooks++){
        host_hook *item=&h->threads.hooks[thread.hooks];
        if(item->bind(item->arg))continue;
        compat_host_thread_unbind(h);
        return 0;
    }
    return 1;
}
int compat_host_escape_arm(Host *h,jmp_buf *jump,uint32_t *code)
{
    if(h!=thread.host || !code || !jump || !compat_host_context_active(h))return 0;
    if(InterlockedCompareExchangePointer((PVOID volatile *)&h->escape_stack,jump,NULL))return 0;
    thread.exit_code=code;
    return 1;
}
void compat_host_escape_disarm(Host *h)
{
    if(!thread.exit_code || thread.host!=h)return;
    thread.exit_code=NULL;
    InterlockedExchangePointer((PVOID volatile *)&h->escape_stack,NULL);
}
int compat_host_escape_terminate_current(uint32_t code)
{
    Host *h=thread.host;
    if(!thread.exit_code || !compat_host_context_active(h))return 0;
    *thread.exit_code=code;
    h->state=COMPAT_HOST_CONTEXT_COMPLETED;
    longjmp(*h->escape_stack,1);
}
int compat_host_context_register(Host *h,void (*fn)(void *),void *data)
{
    if(!fn || !compat_host_context_active(h))return 0;
    host_release *end=h->cleanup+h->cleanup_count;
    for(host_release *r=h->cleanup;r!=end;r++)
        if(data==r->arg && fn==r->release)return 1;
    if(h->cleanup_count==COMPAT_HOST_CLEANUP_LIMIT)return 0;
    *end=(host_release){fn,data};
    h->cleanup_count++;
    return 1;
}
void compat_host_context_release_resources(Host *h)
{
    while(h->cleanup_count){
        host_release r=h->cleanup[--h->cleanup_count];
        r.release(r.arg);
    }
}
int compat_host_text_acquire_writable(Host *h,uint32_t w,uint32_t y,uint32_t unit,uint8_t **data)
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
int compat_host_text_describe(const Host *h,uint32_t *w,uint32_t *y,uint32_t *size)
{
    if(!h || !h->bytes)return 0;
    if(size)*size=h->bytes;
    if(y)*y=h->rows;
    if(w)*w=h->columns;
    return 1;
}
int compat_host_text_snapshot(const Host *h,uint8_t *out,uint32_t n,uint32_t *w,uint32_t *y,uint32_t *size)
{
    if(!out || !h || n<h->bytes || !compat_host_text_describe(h,w,y,size))return 0;
    memcpy(out,h->presentation_text_storage,h->bytes);
    return 1;
}
void compat_host_text_clear(Host *h)
{
    free(h->presentation_text_storage);
    h->presentation_text_storage=NULL;
    h->bytes=h->rows=h->columns=0;
}
void compat_host_context_dispose(Host *h)
{
    compat_host_context_release_resources(h);
    compat_host_text_clear(h);
}
