#include "compat/vm/mvdm_vm_continuation_store_interface.h"
#include "compat/vm/mvdm_vm_wake_interface.h"
#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include <stdlib.h>
#define COMPAT_VM_ICA compat_guest_memory_cpu_access_current()
typedef compat_vm_continuation compat_vm_request;
struct compat_vm_continuation {
    compat_vm_request *next;
    uint64_t generation,id,receipt;
    LONG owners;
    uint32_t vm,length;
    HANDLE stop,answer;
    enum {COMPAT_VM_RUNNING,COMPAT_VM_WAITING,COMPAT_VM_ANSWERED,COMPAT_VM_DONE,COMPAT_VM_CANCELLED} phase;
    void *frame;
    DWORD status;
    compat_vm_completion exit;
};
static compat_vm_request *compat_vm_head;
static uint64_t compat_vm_sequence;
HANDLE compat_vm_continuation_invalidated(compat_vm_request *r){return r?r->stop:NULL;}
uint64_t compat_vm_continuation_generation(const compat_vm_request *r){return r->generation;}
void compat_vm_continuation_release(compat_vm_request *r){
    if(!r || InterlockedDecrement(&r->owners))return;
    if(r->stop)CloseHandle(r->stop);
    if(r->answer)CloseHandle(r->answer);
    if(r->frame)HeapFree(GetProcessHeap(),0,r->frame);
    free(r);
}
uint32_t compat_vm_continuation_begin(uint32_t vm,uint64_t *id,compat_vm_request **out){
    *id=0;*out=NULL;
    compat_vm_request *r=calloc(1,sizeof *r);
    if(!r)return ERROR_NOT_ENOUGH_MEMORY;
    r->owners=1;r->vm=vm;
    r->stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(r->stop)r->answer=CreateEventW(NULL,TRUE,FALSE,NULL);
    DWORD status=r->answer?0:GetLastError();
    if(!status){
        COMPAT_VM_ICA->ica_lock();
        status=compat_vm_wake_generation(vm,&r->generation);
        if(!status){
            r->owners++;r->next=compat_vm_head;
            *out=compat_vm_head=r;*id=r->id=++compat_vm_sequence;
        }
        COMPAT_VM_ICA->ica_unlock();
    }
    if(status)compat_vm_continuation_release(r);
    return status;
}
static compat_vm_request **compat_vm_lookup(uint64_t id){
    compat_vm_request **slot=&compat_vm_head;
    while(*slot && id!=(*slot)->id)slot=&(*slot)->next;
    return slot;
}
static void compat_vm_cancel(compat_vm_request **slot){
    compat_vm_request *r=*slot;
    *slot=r->next;
    r->phase=COMPAT_VM_CANCELLED;
    SetEvent(r->stop);SetEvent(r->answer);
    compat_vm_continuation_release(r);
}
void compat_vm_continuation_abandon(compat_vm_request *r){
    if(!r)return;
    COMPAT_VM_ICA->ica_lock();
    if(r->phase!=COMPAT_VM_CANCELLED)compat_vm_cancel(compat_vm_lookup(r->id));
    COMPAT_VM_ICA->ica_unlock();
}
void compat_vm_continuation_retire(uint32_t vm,uint64_t generation){
    COMPAT_VM_ICA->ica_lock();
    compat_vm_request **slot=&compat_vm_head;
    while(*slot){
        compat_vm_request *r=*slot;
        if(vm && (r->vm!=vm || generation!=r->generation))slot=&r->next;
        else compat_vm_cancel(slot);
    }
    COMPAT_VM_ICA->ica_unlock();
}
DWORD compat_vm_rundown_close(compat_vm_rundown *group){
    if(!group)return 0;
    AcquireSRWLockExclusive(&group->lock);
    group->closing=TRUE;
    ReleaseSRWLockExclusive(&group->lock);
    compat_vm_continuation_retire(0,0);
    AcquireSRWLockExclusive(&group->lock);
    while(group->active && SleepConditionVariableSRW(&group->changed,&group->lock,INFINITE,0)){}
    DWORD status=group->active?GetLastError():0;
    ReleaseSRWLockExclusive(&group->lock);
    return status;
}
static DWORD compat_vm_announce(compat_vm_request *r){
    switch(r->phase){
    case COMPAT_VM_CANCELLED:return ERROR_OPERATION_ABORTED;
    case COMPAT_VM_DONE:return ERROR_INVALID_STATE;
    case COMPAT_VM_RUNNING:return compat_vm_wake_publish(r->vm,r->generation);
    default:return ERROR_BUSY;
    }
}
uint32_t compat_vm_continuation_complete(compat_vm_request *r,const compat_vm_completion *exit){
    COMPAT_VM_ICA->ica_lock();
    DWORD status=compat_vm_announce(r);
    if(!status){r->phase=COMPAT_VM_DONE;r->exit=*exit;}
    COMPAT_VM_ICA->ica_unlock();
    return status;
}
DWORD compat_vm_continuation_consume(uint64_t id,uint32_t vm,compat_vm_completion *out){
    COMPAT_VM_ICA->ica_lock();
    compat_vm_request **slot=compat_vm_lookup(id),*r=*slot;
    DWORD status=!r?ERROR_NOT_FOUND:r->vm!=vm?ERROR_ACCESS_DENIED:r->phase!=COMPAT_VM_DONE?ERROR_IO_INCOMPLETE:0;
    if(!status){*out=r->exit;compat_vm_cancel(slot);}
    COMPAT_VM_ICA->ica_unlock();
    return status;
}
DWORD compat_vm_continuation_post_io(compat_vm_request *r,const compat_vm_text_publication *view,uint64_t *receipt,HANDLE *ready){
    void *packet;
    uint32_t length;
    *ready=NULL;*receipt=0;
    DWORD status=compat_vm_text_pack(view,&packet,&length);
    if(status)return status;
    COMPAT_VM_ICA->ica_lock();
    status=compat_vm_announce(r);
    if(!status){
        ResetEvent(r->answer);
        r->phase=COMPAT_VM_WAITING;r->length=length;r->frame=packet;
        *ready=r->answer;*receipt=r->receipt=++compat_vm_sequence;
    }
    COMPAT_VM_ICA->ica_unlock();
    if(status)HeapFree(GetProcessHeap(),0,packet);
    return status;
}
static DWORD compat_vm_check_frame(compat_vm_request *r,uint32_t vm){
    if(r && vm!=r->vm)return ERROR_ACCESS_DENIED;
    return r && r->frame?0:ERROR_NOT_FOUND;
}
DWORD compat_vm_continuation_read_io(uint64_t id,uint32_t vm,uint64_t *receipt,void *data,uint32_t size,uint32_t *required){
    COMPAT_VM_ICA->ica_lock();
    compat_vm_request *r=*compat_vm_lookup(id);
    DWORD status=compat_vm_check_frame(r,vm);
    *required=status?0:r->length;
    *receipt=status?0:r->receipt;
    if(!status){
        if(data && size>=r->length)memcpy(data,r->frame,r->length);
        else status=ERROR_INSUFFICIENT_BUFFER;
    }
    COMPAT_VM_ICA->ica_unlock();
    return status;
}
DWORD compat_vm_continuation_ack_io(uint64_t id,uint32_t vm,uint64_t receipt,DWORD result){
    COMPAT_VM_ICA->ica_lock();
    compat_vm_request *r=*compat_vm_lookup(id);
    DWORD status=compat_vm_check_frame(r,vm);
    if(!status){
        if(receipt!=r->receipt)status=ERROR_NOT_FOUND;
        else if(r->phase!=COMPAT_VM_WAITING)status=ERROR_INVALID_STATE;
        else {r->phase=COMPAT_VM_ANSWERED;r->status=result;SetEvent(r->answer);}
    }
    COMPAT_VM_ICA->ica_unlock();
    return status;
}
DWORD compat_vm_continuation_finish_io(compat_vm_request *r,uint64_t receipt,DWORD failure){
    COMPAT_VM_ICA->ica_lock();
    BOOL cancelled=r->phase==COMPAT_VM_CANCELLED;
    DWORD status=cancelled?ERROR_OPERATION_ABORTED:ERROR_NOT_FOUND;
    if(r->frame && receipt==r->receipt){
        if(!cancelled && !failure && r->phase!=COMPAT_VM_ANSWERED)status=ERROR_IO_INCOMPLETE;
        else{
            /* A guest ACK recorded under ICA settles the frame even if a channel stop woke the waiter. */
            if(!cancelled){status=r->phase==COMPAT_VM_ANSWERED?r->status:failure;r->phase=COMPAT_VM_RUNNING;}
            HeapFree(GetProcessHeap(),0,r->frame);
            r->frame=NULL;
        }
    }
    COMPAT_VM_ICA->ica_unlock();
    return status;
}
