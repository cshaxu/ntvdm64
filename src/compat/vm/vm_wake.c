#include "compat/vm/mvdm_vm_notification_interface.h"
#include "compat/vm/mvdm_vm_wake_interface.h"
#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include <stdlib.h>
#define COMPAT_VM_ICA compat_guest_memory_cpu_access_current()
typedef struct compat_vm_inbox {
    struct compat_vm_inbox *next;
    compat_vm_wake_identity owner;
    uint64_t order;
    size_t length;
} compat_vm_inbox;
static compat_vm_inbox *compat_vm_registry;
static compat_vm_inbox **compat_vm_locate(uint32_t vm){
    compat_vm_inbox **link=&compat_vm_registry;
    for(;*link && vm!=(*link)->owner.vm;link=&(*link)->next){}
    return link;
}
DWORD compat_vm_wake_register(uint32_t vm,uint64_t generation){
    if(!(vm && generation))return ERROR_INVALID_PARAMETER;
    COMPAT_VM_ICA->ica_lock();
    DWORD status=compat_vm_notification_snapshot(NULL);
    if(!status){
        compat_vm_inbox **link=compat_vm_locate(vm);
        if(*link)status=ERROR_ALREADY_EXISTS;
        else if(!(*link=calloc(1,sizeof(compat_vm_inbox))))status=ERROR_NOT_ENOUGH_MEMORY;
        else (*link)->owner=(compat_vm_wake_identity){vm,generation};
    }
    COMPAT_VM_ICA->ica_unlock();
    return status;
}
DWORD compat_vm_wake_generation(uint32_t vm,uint64_t *out){
    DWORD status=compat_vm_notification_snapshot(NULL);
    if(status)return status;
    compat_vm_inbox *box=*compat_vm_locate(vm);
    if(box)*out=box->owner.generation;
    return box?0:ERROR_NOT_FOUND;
}
static void compat_vm_unlink_box(compat_vm_inbox **link){
    compat_vm_inbox *rest=(*link)->next;
    free(*link);*link=rest;
}
void compat_vm_wake_reset(void){
    COMPAT_VM_ICA->ica_lock();
    while(compat_vm_registry)compat_vm_unlink_box(&compat_vm_registry);
    COMPAT_VM_ICA->ica_unlock();
}
DWORD compat_vm_wake_retire(uint32_t vm,uint64_t generation){
    COMPAT_VM_ICA->ica_lock();
    compat_vm_inbox **link=compat_vm_locate(vm);
    BOOL match=*link && generation==(*link)->owner.generation;
    if(match)compat_vm_unlink_box(link);
    COMPAT_VM_ICA->ica_unlock();
    return match?0:ERROR_NOT_FOUND;
}
DWORD compat_vm_wake_publish(uint32_t vm,uint64_t generation){
    compat_vm_inbox *box=*compat_vm_locate(vm);
    if(!box || generation!=box->owner.generation)return ERROR_NOT_FOUND;
    DWORD status=compat_vm_notification_post();
    return status || box->order?status:compat_vm_notification_snapshot(&box->order);
}
DWORD compat_vm_wake_take(compat_vm_wake_identity *id){
    COMPAT_VM_ICA->ica_lock();
    compat_vm_inbox *first=NULL;
    for(compat_vm_inbox *it=compat_vm_registry;it;it=it->next)
        if(it->order && (!first || first->order>it->order))first=it;
    DWORD status=first?0:ERROR_NO_MORE_ITEMS;
    if(first){first->order=0;*id=first->owner;}
    COMPAT_VM_ICA->ica_unlock();
    return status;
}
DWORD compat_vm_wake_return_input(uint32_t vm,uint64_t generation,const compat_console_io_input *data,uint32_t count){
    COMPAT_VM_ICA->ica_lock();
    compat_vm_inbox **link=compat_vm_locate(vm),*box=*link;
    DWORD status=0;
    if(!box || generation!=box->owner.generation)status=ERROR_NOT_FOUND;
    else if(count>(SIZE_MAX-sizeof(compat_vm_inbox))/sizeof(*data)-box->length)status=ERROR_ARITHMETIC_OVERFLOW;
    else if(count){
        size_t total=box->length+count;
        box=realloc(box,sizeof(compat_vm_inbox)+total*sizeof(*data));
        if(!box)status=ERROR_NOT_ENOUGH_MEMORY;
        else {memcpy((compat_console_io_input *)(box+1)+box->length,data,count*sizeof(*data));box->length=total;*link=box;}
    }
    COMPAT_VM_ICA->ica_unlock();
    return status;
}
DWORD compat_vm_wake_read_input(uint32_t vm,uint64_t generation,compat_console_io_input *out,BOOL consume){
    compat_vm_inbox *box=*compat_vm_locate(vm);
    if(!box || generation!=box->owner.generation)return ERROR_NOT_FOUND;
    if(!box->length)return ERROR_NO_MORE_ITEMS;
    compat_console_io_input *keys=(compat_console_io_input *)(box+1); *out=keys[0];
    if(consume)memmove(keys,keys+1,sizeof(*out)*--box->length);
    return 0;
}
