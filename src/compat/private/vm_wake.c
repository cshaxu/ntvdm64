#include "compat/include/mvdm_vm_notification.h"
#include "compat/include/mvdm_vm_wake.h"
#include "compat/include/mvdm_cpu_access.h"
#include <stdlib.h>
#define ICA mvdm_cpu_access_current()
typedef struct inbox {
    struct inbox *next;
    mvdm_vm_wake_identity owner;
    uint64_t order;
    size_t length;
} inbox;
static inbox *registry;
static inbox **locate(uint32_t vm){
    inbox **link=&registry;
    for(;*link && vm!=(*link)->owner.vm;link=&(*link)->next){}
    return link;
}
DWORD mvdm_vm_wake_register(uint32_t vm,uint64_t generation){
    if(!(vm && generation))return ERROR_INVALID_PARAMETER;
    ICA->ica_lock();
    DWORD status=mvdm_vm_notification_snapshot(NULL);
    if(!status){
        inbox **link=locate(vm);
        if(*link)status=ERROR_ALREADY_EXISTS;
        else if(!(*link=calloc(1,sizeof(inbox))))status=ERROR_NOT_ENOUGH_MEMORY;
        else (*link)->owner=(mvdm_vm_wake_identity){vm,generation};
    }
    ICA->ica_unlock();
    return status;
}
DWORD mvdm_vm_wake_generation(uint32_t vm,uint64_t *out){
    DWORD status=mvdm_vm_notification_snapshot(NULL);
    if(status)return status;
    inbox *box=*locate(vm);
    if(box)*out=box->owner.generation;
    return box?0:ERROR_NOT_FOUND;
}
static void unlink_box(inbox **link){
    inbox *rest=(*link)->next;
    free(*link);*link=rest;
}
void mvdm_vm_wake_reset(void){
    ICA->ica_lock();
    while(registry)unlink_box(&registry);
    ICA->ica_unlock();
}
DWORD mvdm_vm_wake_retire(uint32_t vm,uint64_t generation){
    ICA->ica_lock();
    inbox **link=locate(vm);
    BOOL match=*link && generation==(*link)->owner.generation;
    if(match)unlink_box(link);
    ICA->ica_unlock();
    return match?0:ERROR_NOT_FOUND;
}
DWORD mvdm_vm_wake_publish(uint32_t vm,uint64_t generation){
    inbox *box=*locate(vm);
    if(!box || generation!=box->owner.generation)return ERROR_NOT_FOUND;
    DWORD status=mvdm_vm_notification_post();
    return status || box->order?status:mvdm_vm_notification_snapshot(&box->order);
}
DWORD mvdm_vm_wake_take(mvdm_vm_wake_identity *id){
    ICA->ica_lock();
    inbox *first=NULL;
    for(inbox *it=registry;it;it=it->next)
        if(it->order && (!first || first->order>it->order))first=it;
    DWORD status=first?0:ERROR_NO_MORE_ITEMS;
    if(first){first->order=0;*id=first->owner;}
    ICA->ica_unlock();
    return status;
}
DWORD mvdm_vm_wake_return_input(uint32_t vm,uint64_t generation,const console_io_input *data,uint32_t count){
    ICA->ica_lock();
    inbox **link=locate(vm),*box=*link;
    DWORD status=0;
    if(!box || generation!=box->owner.generation)status=ERROR_NOT_FOUND;
    else if(count>(SIZE_MAX-sizeof(inbox))/sizeof(*data)-box->length)status=ERROR_ARITHMETIC_OVERFLOW;
    else if(count){
        size_t total=box->length+count;
        box=realloc(box,sizeof(inbox)+total*sizeof(*data));
        if(!box)status=ERROR_NOT_ENOUGH_MEMORY;
        else {memcpy((console_io_input *)(box+1)+box->length,data,count*sizeof(*data));box->length=total;*link=box;}
    }
    ICA->ica_unlock();
    return status;
}
DWORD mvdm_vm_wake_read_input(uint32_t vm,uint64_t generation,console_io_input *out,BOOL consume){
    inbox *box=*locate(vm);
    if(!box || generation!=box->owner.generation)return ERROR_NOT_FOUND;
    if(!box->length)return ERROR_NO_MORE_ITEMS;
    console_io_input *keys=(console_io_input *)(box+1); *out=keys[0];
    if(consume)memmove(keys,keys+1,sizeof(*out)*--box->length);
    return 0;
}
