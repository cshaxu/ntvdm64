#include "compat/include/mvdm_vm_continuation_store.h"
#include "compat/include/mvdm_vm_wake.h"
#include "compat/include/mvdm_cpu_access.h"
#include <stdlib.h>
#define ICA mvdm_cpu_access_current()
typedef mvdm_vm_continuation Request;
struct mvdm_vm_continuation {
    Request *next;
    uint64_t generation,id,receipt;
    LONG owners;
    uint32_t vm,length;
    HANDLE stop,answer;
    enum {RUNNING,WAITING,ANSWERED,DONE,CANCELLED} phase;
    void *frame;
    DWORD status;
    mvdm_vm_completion exit;
};
static Request *head;
static uint64_t sequence;
HANDLE mvdm_vm_continuation_invalidated(Request *r){return r?r->stop:NULL;}
uint64_t mvdm_vm_continuation_generation(const Request *r){return r->generation;}
void mvdm_vm_continuation_release(Request *r){
    if(!r || InterlockedDecrement(&r->owners))return;
    if(r->stop)CloseHandle(r->stop);
    if(r->answer)CloseHandle(r->answer);
    if(r->frame)HeapFree(GetProcessHeap(),0,r->frame);
    free(r);
}
uint32_t mvdm_vm_continuation_begin(uint32_t vm,uint64_t *id,Request **out){
    *id=0;*out=NULL;
    Request *r=calloc(1,sizeof *r);
    if(!r)return ERROR_NOT_ENOUGH_MEMORY;
    r->owners=1;r->vm=vm;
    r->stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(r->stop)r->answer=CreateEventW(NULL,TRUE,FALSE,NULL);
    DWORD status=r->answer?0:GetLastError();
    if(!status){
        ICA->ica_lock();
        status=mvdm_vm_wake_generation(vm,&r->generation);
        if(!status){
            r->owners++;r->next=head;
            *out=head=r;*id=r->id=++sequence;
        }
        ICA->ica_unlock();
    }
    if(status)mvdm_vm_continuation_release(r);
    return status;
}
static Request **lookup(uint64_t id){
    Request **slot=&head;
    while(*slot && id!=(*slot)->id)slot=&(*slot)->next;
    return slot;
}
static void cancel(Request **slot){
    Request *r=*slot;
    *slot=r->next;
    r->phase=CANCELLED;
    SetEvent(r->stop);SetEvent(r->answer);
    mvdm_vm_continuation_release(r);
}
void mvdm_vm_continuation_abandon(Request *r){
    if(!r)return;
    ICA->ica_lock();
    if(r->phase!=CANCELLED)cancel(lookup(r->id));
    ICA->ica_unlock();
}
void mvdm_vm_continuation_retire(uint32_t vm,uint64_t generation){
    ICA->ica_lock();
    Request **slot=&head;
    while(*slot){
        Request *r=*slot;
        if(vm && (r->vm!=vm || generation!=r->generation))slot=&r->next;
        else cancel(slot);
    }
    ICA->ica_unlock();
}
DWORD mvdm_vm_rundown_close(mvdm_vm_rundown *group){
    if(!group)return 0;
    AcquireSRWLockExclusive(&group->lock);
    group->closing=TRUE;
    ReleaseSRWLockExclusive(&group->lock);
    mvdm_vm_continuation_retire(0,0);
    AcquireSRWLockExclusive(&group->lock);
    while(group->active && SleepConditionVariableSRW(&group->changed,&group->lock,INFINITE,0)){}
    DWORD status=group->active?GetLastError():0;
    ReleaseSRWLockExclusive(&group->lock);
    return status;
}
static DWORD announce(Request *r){
    switch(r->phase){
    case CANCELLED:return ERROR_OPERATION_ABORTED;
    case DONE:return ERROR_INVALID_STATE;
    case RUNNING:return mvdm_vm_wake_publish(r->vm,r->generation);
    default:return ERROR_BUSY;
    }
}
uint32_t mvdm_vm_continuation_complete(Request *r,const mvdm_vm_completion *exit){
    ICA->ica_lock();
    DWORD status=announce(r);
    if(!status){r->phase=DONE;r->exit=*exit;}
    ICA->ica_unlock();
    return status;
}
DWORD mvdm_vm_continuation_consume(uint64_t id,uint32_t vm,mvdm_vm_completion *out){
    ICA->ica_lock();
    Request **slot=lookup(id),*r=*slot;
    DWORD status=!r?ERROR_NOT_FOUND:r->vm!=vm?ERROR_ACCESS_DENIED:r->phase!=DONE?ERROR_IO_INCOMPLETE:0;
    if(!status){*out=r->exit;cancel(slot);}
    ICA->ica_unlock();
    return status;
}
DWORD mvdm_vm_continuation_post_io(Request *r,const ntvdm_vm_text_publication *view,uint64_t *receipt,HANDLE *ready){
    void *packet;
    uint32_t length;
    *ready=NULL;*receipt=0;
    DWORD status=ntvdm_vm_text_pack(view,&packet,&length);
    if(status)return status;
    ICA->ica_lock();
    status=announce(r);
    if(!status){
        ResetEvent(r->answer);
        r->phase=WAITING;r->length=length;r->frame=packet;
        *ready=r->answer;*receipt=r->receipt=++sequence;
    }
    ICA->ica_unlock();
    if(status)HeapFree(GetProcessHeap(),0,packet);
    return status;
}
static DWORD check_frame(Request *r,uint32_t vm){
    if(r && vm!=r->vm)return ERROR_ACCESS_DENIED;
    return r && r->frame?0:ERROR_NOT_FOUND;
}
DWORD mvdm_vm_continuation_read_io(uint64_t id,uint32_t vm,uint64_t *receipt,void *data,uint32_t size,uint32_t *required){
    ICA->ica_lock();
    Request *r=*lookup(id);
    DWORD status=check_frame(r,vm);
    *required=status?0:r->length;
    *receipt=status?0:r->receipt;
    if(!status){
        if(data && size>=r->length)memcpy(data,r->frame,r->length);
        else status=ERROR_INSUFFICIENT_BUFFER;
    }
    ICA->ica_unlock();
    return status;
}
DWORD mvdm_vm_continuation_ack_io(uint64_t id,uint32_t vm,uint64_t receipt,DWORD result){
    ICA->ica_lock();
    Request *r=*lookup(id);
    DWORD status=check_frame(r,vm);
    if(!status){
        if(receipt!=r->receipt)status=ERROR_NOT_FOUND;
        else if(r->phase!=WAITING)status=ERROR_INVALID_STATE;
        else {r->phase=ANSWERED;r->status=result;SetEvent(r->answer);}
    }
    ICA->ica_unlock();
    return status;
}
DWORD mvdm_vm_continuation_finish_io(Request *r,uint64_t receipt,DWORD failure){
    ICA->ica_lock();
    BOOL cancelled=r->phase==CANCELLED;
    DWORD status=cancelled?ERROR_OPERATION_ABORTED:ERROR_NOT_FOUND;
    if(r->frame && receipt==r->receipt){
        if(!cancelled && !failure && r->phase!=ANSWERED)status=ERROR_IO_INCOMPLETE;
        else{
            /* A guest ACK recorded under ICA settles the frame even if a channel stop woke the waiter. */
            if(!cancelled){status=r->phase==ANSWERED?r->status:failure;r->phase=RUNNING;}
            HeapFree(GetProcessHeap(),0,r->frame);
            r->frame=NULL;
        }
    }
    ICA->ica_unlock();
    return status;
}
