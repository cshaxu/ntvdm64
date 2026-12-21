#include "compat/include/mvdm_vm_continuation_store.h"
#include "compat/include/mvdm_vm_wake.h"
#include "compat/include/mvdm_vm_io.h"
#include "compat/include/mvdm_cpu_access.h"
#include <stdlib.h>
#define LOCK() mvdm_cpu_access_current()->ica_lock()
#define UNLOCK() mvdm_cpu_access_current()->ica_unlock()
typedef struct mvdm_vm_continuation task;
struct mvdm_vm_continuation {
    task *next;
    HANDLE invalid,ready;
    uint64_t token,generation,ticket;
    uint32_t vm,bytes;
    DWORD error;
    LONG refs;
    BOOL complete,retired,ack;
    mvdm_vm_completion result;
    void *data;
};
static task *tasks;
static uint64_t serial;
HANDLE mvdm_vm_continuation_invalidated(task *p){return p?p->invalid:NULL;}
uint64_t mvdm_vm_continuation_generation(const task *p){return p->generation;}
void mvdm_vm_continuation_release(task *p)
{
    if(p && !InterlockedDecrement(&p->refs)){
        if(p->ready)CloseHandle(p->ready);
        if(p->invalid)CloseHandle(p->invalid);
        if(p->data)HeapFree(GetProcessHeap(),0,p->data);
        free(p);
    }
}
static task **find(uint64_t token)
{
    task **at=&tasks;
    while(*at && (*at)->token!=token)at=&(*at)->next;
    return at;
}
static DWORD check_owner(task *p,uint32_t vm)
{
    return !p?ERROR_NOT_FOUND:p->vm!=vm?ERROR_ACCESS_DENIED:0;
}
uint32_t mvdm_vm_continuation_begin(uint32_t vm,uint64_t *id,task **out)
{
    *out=NULL;*id=0;
    task *p=calloc(1,sizeof(*p));
    if(!p)return ERROR_NOT_ENOUGH_MEMORY;
    p->refs=1;
    if(!(p->invalid=CreateEventW(NULL,TRUE,FALSE,NULL))||!(p->ready=CreateEventW(NULL,TRUE,FALSE,NULL))){
        DWORD e=GetLastError();mvdm_vm_continuation_release(p);return e;
    }
    LOCK();
    DWORD e=mvdm_vm_wake_generation(vm,&p->generation);
    if(!e){
        p->vm=vm;p->refs=2;p->next=tasks;tasks=p;
        *id=p->token=++serial;*out=p;
    }
    UNLOCK();
    if(e)mvdm_vm_continuation_release(p);
    return e;
}
static void detach(task **at)
{
    task *p=*at;
    *at=p->next;p->retired=TRUE;
    SetEvent(p->invalid);SetEvent(p->ready);
    mvdm_vm_continuation_release(p);
}
void mvdm_vm_continuation_abandon(task *p)
{
    if(!p)return;
    LOCK();
    if(!p->retired)detach(find(p->token));
    UNLOCK();
}
void mvdm_vm_continuation_retire(uint32_t vm,uint64_t gen)
{
    LOCK();
    for(task **at=&tasks;*at;){
        task *p=*at;
        if(!vm || (vm==p->vm && gen==p->generation))detach(at);
        else at=&p->next;
    }
    UNLOCK();
}
DWORD mvdm_vm_rundown_close(mvdm_vm_rundown *owner)
{
    if(!owner)return 0;
    AcquireSRWLockExclusive(&owner->lock);owner->closing=TRUE;ReleaseSRWLockExclusive(&owner->lock);
    mvdm_vm_continuation_retire(0,0);
    DWORD e=0;
    AcquireSRWLockExclusive(&owner->lock);
    while(owner->active)
        if(!SleepConditionVariableSRW(&owner->changed,&owner->lock,INFINITE,0)){e=GetLastError();break;}
    ReleaseSRWLockExclusive(&owner->lock);return e;
}
static DWORD publish_locked(task *p)
{
    return p->retired?ERROR_OPERATION_ABORTED:p->complete?ERROR_INVALID_STATE:
        p->data?ERROR_BUSY:mvdm_vm_wake_publish(p->vm,p->generation);
}
uint32_t mvdm_vm_continuation_complete(task *p,const mvdm_vm_completion *result)
{
    LOCK();
    DWORD rc=publish_locked(p);
    if(!rc){p->result=*result;p->complete=TRUE;}
    UNLOCK();return rc;
}
DWORD mvdm_vm_continuation_consume(uint64_t token,uint32_t vm,mvdm_vm_completion *out)
{
    LOCK();
    task **at=find(token);
    DWORD rc=check_owner(*at,vm);
    if(!rc && !(*at)->complete)rc=ERROR_IO_INCOMPLETE;
    if(!rc){*out=(*at)->result;detach(at);}
    UNLOCK();return rc;
}
DWORD mvdm_vm_continuation_post_io(task *p,const ntvdm_vm_text_publication *v,uint64_t *ticket,HANDLE *ready)
{
    void *data;uint32_t bytes;
    *ticket=0;*ready=NULL;
    DWORD rc=ntvdm_vm_text_pack(v,&data,&bytes);
    if(rc)return rc;
    LOCK();
    rc=publish_locked(p);
    if(!rc){
        ResetEvent(p->ready);p->data=data;p->bytes=bytes;p->ack=FALSE;
        *ticket=p->ticket=++serial;*ready=p->ready;
    }
    UNLOCK();
    if(rc)HeapFree(GetProcessHeap(),0,data);
    return rc;
}
DWORD mvdm_vm_continuation_read_io(uint64_t id,uint32_t vm,uint64_t *ticket,void *dst,uint32_t cap,uint32_t *bytes)
{
    task *p;*bytes=0;*ticket=0;
    LOCK();
    p=*find(id);
    DWORD rc=check_owner(p,vm);
    if(!rc && !p->data)rc=ERROR_NOT_FOUND;
    if(!rc){
        *bytes=p->bytes;*ticket=p->ticket;
        if(!dst || cap<p->bytes)rc=ERROR_INSUFFICIENT_BUFFER;
        else memcpy(dst,p->data,p->bytes);
    }
    UNLOCK();return rc;
}
DWORD mvdm_vm_continuation_ack_io(uint64_t id,uint32_t vm,uint64_t ticket,DWORD error)
{
    LOCK();
    task *p=*find(id);
    DWORD rc=check_owner(p,vm);
    if(!rc && (!p->data || p->ticket!=ticket))rc=ERROR_NOT_FOUND;
    if(!rc && p->ack)rc=ERROR_INVALID_STATE;
    if(!rc){p->ack=TRUE;p->error=error;SetEvent(p->ready);}
    UNLOCK();return rc;
}
DWORD mvdm_vm_continuation_finish_io(task *p,uint64_t ticket,DWORD error)
{
    LOCK();
    DWORD rc=p->retired?ERROR_OPERATION_ABORTED:(!p->data || p->ticket!=ticket)?ERROR_NOT_FOUND:
        error?error:p->ack?p->error:ERROR_IO_INCOMPLETE;
    if(p->data && p->ticket==ticket && (p->retired||error||p->ack)){
        HeapFree(GetProcessHeap(),0,p->data);p->data=NULL;
    }
    UNLOCK();return rc;
}
