#include "compat/include/host_context.h"
#include <windows.h>
#include <stdlib.h>
#include <string.h>

typedef compat_host_context host;
static __declspec(thread) struct binding {
    host *owner;
    uint32_t role,bound,*completion;
    int finishing;
} current;
host *compat_host_context_current(void) {return current.owner;}
int compat_host_context_active(const host *h) {return compat_host_context_valid(h) && h->state==COMPAT_HOST_CONTEXT_ACTIVE;}
int compat_host_context_valid(const host *h) {return h && h->threads.count>=0 && h->cleanup_count<=_countof(h->cleanup);}
uint32_t compat_host_thread_count(const host *h) {return h->threads.count;}
uint32_t compat_host_thread_owner_count(const host *h,uint32_t role) {return role<3?h->threads.owners[role]:0;}
int compat_host_thread_is_finishing(void) {return current.finishing;}

int compat_host_thread_register(host *h,compat_host_thread_hook_fn bind,compat_host_thread_hook_fn unbind,void *arg)
{
    if(!h||!bind||!unbind||h->threads.hook_count>=COMPAT_HOST_THREAD_HOOK_LIMIT)return 0;
    if(current.owner==h){
        if(!bind(arg))return 0;
        ++current.bound;
    }
    h->threads.hooks[h->threads.hook_count++]=(host_hook){bind,unbind,arg};
    return 1;
}
int compat_host_thread_unregister(host *h,compat_host_thread_hook_fn bind,compat_host_thread_hook_fn unbind,void *arg)
{
    if(!h||!h->threads.hook_count)return 0;
    host_hook *hook=h->threads.hooks+h->threads.hook_count-1;
    if(hook->bind!=bind||hook->unbind!=unbind||hook->arg!=arg)return 0;
    if(current.owner==h && current.bound==h->threads.hook_count)--current.bound;
    --h->threads.hook_count;
    return 1;
}
int compat_host_thread_unbind(host *h)
{
    if(!h||current.owner!=h||current.completion)return 0;
    while(current.bound){
        host_hook *hook=h->threads.hooks+current.bound-1;
        if(!hook->unbind(hook->arg))return 0;
        --current.bound;
    }
    InterlockedDecrement(&h->threads.owners[current.role]);
    current=(struct binding){0};
    InterlockedDecrement(&h->threads.count);
    return 1;
}
int compat_host_thread_finish(host *h)
{
    current.finishing=1;
    int ok=0; __try { ok=compat_host_thread_unbind(h); } __finally { current.finishing=0; }
    return ok;
}
int compat_host_thread_bind(host *h,uint32_t role,const char *source)
{
    if(current.owner || !h || role>=3)return 0;
    if(!compat_host_context_active(h) &&
       (role!=COMPAT_HOST_THREAD_UNSPECIFIED || h->state!=COMPAT_HOST_CONTEXT_READY))return 0;
    current.owner=h;current.role=role;
    InterlockedIncrement(&h->threads.count);
    if(InterlockedIncrement(&h->threads.owners[role])==1 && role==COMPAT_HOST_THREAD_ORIGINAL_WORKER)
        strncpy_s(h->threads.original_worker_source,COMPAT_HOST_THREAD_SOURCE_BYTES,source?source:"",_TRUNCATE);
    while(current.bound<h->threads.hook_count){
        host_hook *hook=h->threads.hooks+current.bound;
        if(!hook->bind(hook->arg)){compat_host_thread_unbind(h);return 0;}
        ++current.bound;
    }
    return 1;
}
int compat_host_escape_arm(host *h,jmp_buf *target,uint32_t *result)
{
    if(!compat_host_context_active(h)||current.owner!=h||!target||!result||
       InterlockedCompareExchangePointer((void *volatile *)&h->escape_stack,target,NULL))return 0;
    current.completion=result;
    return 1;
}
void compat_host_escape_disarm(host *h)
{
    if(h && current.owner==h && current.completion){
        current.completion=NULL;
        InterlockedExchangePointer((void *volatile *)&h->escape_stack,NULL);
    }
}
int compat_host_escape_terminate_current(uint32_t result)
{
    if(!current.completion||!compat_host_context_active(current.owner))return 0;
    *current.completion=result;
    current.owner->state=COMPAT_HOST_CONTEXT_COMPLETED;
    longjmp(*current.owner->escape_stack,1);
}
int compat_host_context_register(host *h,void (*release)(void *),void *arg)
{
    if(!compat_host_context_active(h)||!release)return 0;
    for(unsigned i=0;i<h->cleanup_count;++i)
        if(h->cleanup[i].release==release&&h->cleanup[i].arg==arg)return 1;
    if(h->cleanup_count>=_countof(h->cleanup))return 0;
    h->cleanup[h->cleanup_count++]=(host_release){release,arg};
    return 1;
}
void compat_host_context_release_resources(host *h)
{
    while(h->cleanup_count){
        host_release entry=h->cleanup[--h->cleanup_count];
        entry.release(entry.arg);
    }
}
int compat_host_text_acquire_writable(host *h,uint32_t cols,uint32_t rows,uint32_t stride,uint8_t **out)
{
    if(!compat_host_context_active(h)||!out||!cols||!rows||!stride||cols>UINT32_MAX/rows/stride)return 0;
    uint32_t bytes=cols*rows*stride;
    if(bytes!=h->bytes){
        void *p=calloc(1,bytes);
        if(!p)return 0;
        free(h->presentation_text_storage);
        h->presentation_text_storage=p;
    }
    h->columns=cols;h->rows=rows;h->bytes=bytes;
    *out=h->presentation_text_storage;
    return 1;
}
int compat_host_text_snapshot(const host *h,uint8_t *dest,uint32_t capacity,uint32_t *cols,uint32_t *rows,uint32_t *bytes)
{
    if(!h||!h->bytes||!dest||capacity<h->bytes)return 0;
    memcpy(dest,h->presentation_text_storage,h->bytes);
    if(cols)*cols=h->columns;
    if(rows)*rows=h->rows;
    if(bytes)*bytes=h->bytes;
    return 1;
}
void compat_host_text_clear(host *h)
{
    free(h->presentation_text_storage);h->presentation_text_storage=NULL;
    h->columns=h->rows=h->bytes=0;
}
void compat_host_context_dispose(host *h)
{
    compat_host_context_release_resources(h);
    compat_host_text_clear(h);
}


int compat_host_text_describe(const host *h,uint32_t *w,uint32_t *height,uint32_t *bytes)
{
    if(!h || !h->bytes)return 0;
    *w=h->columns;*height=h->rows;*bytes=h->bytes;
    return 1;
}
