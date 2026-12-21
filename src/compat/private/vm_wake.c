#include "compat/include/mvdm_vm_wake.h"
#include "compat/include/mvdm_vm_notification.h"
#include "compat/include/mvdm_cpu_access.h"
#include <stdlib.h>
#define cpu mvdm_cpu_access_current()
typedef struct wake {
    struct wake *next;
    mvdm_vm_wake_identity id;
    uint64_t serial;
    console_io_input *input;
    uint32_t count;
} wake;
static wake *list;
static wake **slot(uint32_t vm)
{
    wake **p=&list;
    while(*p && (*p)->id.vm!=vm)p=&(*p)->next;
    return p;
}
DWORD mvdm_vm_wake_register(uint32_t vm,uint64_t gen)
{
    if(!vm || !gen)return ERROR_INVALID_PARAMETER;
    cpu->ica_lock();
    DWORD rc=mvdm_vm_notification_snapshot(NULL);
    if(!rc && *slot(vm))rc=ERROR_ALREADY_EXISTS;
    if(!rc){
        wake *w=calloc(1,sizeof(*w));
        if(!w)rc=ERROR_NOT_ENOUGH_MEMORY;
        else {w->id=(mvdm_vm_wake_identity){vm,gen};w->next=list;list=w;}
    }
    cpu->ica_unlock();return rc;
}
DWORD mvdm_vm_wake_generation(uint32_t vm,uint64_t *gen)
{
    wake *w=*slot(vm);
    DWORD rc=mvdm_vm_notification_snapshot(NULL);
    if(rc || !w)return rc?rc:ERROR_NOT_FOUND;
    *gen=w->id.generation;return 0;
}
static void remove_one(wake **p)
{
    wake *w=*p;*p=w->next;free(w->input);free(w);
}
DWORD mvdm_vm_wake_retire(uint32_t vm,uint64_t gen)
{
    cpu->ica_lock();
    wake **p=slot(vm);
    DWORD rc=*p && (*p)->id.generation==gen?0:ERROR_NOT_FOUND;
    if(!rc)remove_one(p);
    cpu->ica_unlock();return rc;
}
void mvdm_vm_wake_reset(void)
{
    cpu->ica_lock();
    while(list)remove_one(&list);
    cpu->ica_unlock();
}
DWORD mvdm_vm_wake_publish(uint32_t vm,uint64_t gen)
{
    wake *w=*slot(vm);
    if(!w || w->id.generation!=gen)return ERROR_NOT_FOUND;
    DWORD rc=mvdm_vm_notification_post();
    if(!rc && !w->serial)rc=mvdm_vm_notification_snapshot(&w->serial);
    return rc;
}
DWORD mvdm_vm_wake_take(mvdm_vm_wake_identity *out)
{
    cpu->ica_lock();
    wake *next=NULL;
    for(wake *w=list;w;w=w->next)
        if(w->serial && (!next || w->serial<next->serial))next=w;
    if(next){*out=next->id;next->serial=0;}
    cpu->ica_unlock();return next?0:ERROR_NO_MORE_ITEMS;
}
DWORD mvdm_vm_wake_return_input(uint32_t vm,uint64_t gen,const console_io_input *keys,uint32_t n)
{
    cpu->ica_lock();
    wake *w=*slot(vm);DWORD rc=0;
    if(!w || w->id.generation!=gen)rc=ERROR_NOT_FOUND;
    else if(n>SIZE_MAX/sizeof(*keys)-w->count)rc=ERROR_ARITHMETIC_OVERFLOW;
    else if(n){
        console_io_input *p=realloc(w->input,(w->count+n)*sizeof(*keys));
        if(!p)rc=ERROR_NOT_ENOUGH_MEMORY;
        else {memcpy(p+w->count,keys,n*sizeof(*keys));w->input=p;w->count+=n;}
    }
    cpu->ica_unlock();return rc;
}
DWORD mvdm_vm_wake_read_input(uint32_t vm,uint64_t gen,console_io_input *key,BOOL remove)
{
    wake *w=*slot(vm);
    if(!w || w->id.generation!=gen)return ERROR_NOT_FOUND;
    if(!w->count)return ERROR_NO_MORE_ITEMS;
    *key=*w->input;
    if(remove)memmove(w->input,w->input+1,--w->count*sizeof(*key));
    return 0;
}
