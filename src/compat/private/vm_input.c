#include "compat/include/mvdm_vm_io.h"
#include "compat/include/mvdm_vm_wake.h"
#include "compat/include/console_services.h"
#include "compat/include/mvdm_cpu_access.h"
typedef console_io_input Record;
typedef mvdm_vm_input Queue;
static DWORD enqueue(Queue *q,const Record *data,uint32_t n,BOOL front){
    DWORD status=0;
    AcquireSRWLockExclusive(&q->lock);
    if(n>ARRAYSIZE(q->keys)-q->count)status=ERROR_NOT_ENOUGH_MEMORY;
    else if(!SetEvent(q->ready))status=GetLastError();
    else{
        if(front)memmove(q->keys+n,q->keys,sizeof(*data)*q->count);
        memcpy(q->keys+(front?0:q->count),data,sizeof(*data)*n);
        q->count+=n;
    }
    ReleaseSRWLockExclusive(&q->lock);
    return status;
}
DWORD mvdm_vm_input_operation(Queue *q,const console_io_request *req,console_io_reply *out){
    uint32_t n=req->state.count;
    if(!n || n>ARRAYSIZE(q->keys) || req->state.mode>CONSOLE_IO_INPUT_RETURNABLE)return ERROR_INVALID_PARAMETER;
    DWORD status=0;
    if(req->operation==CONSOLE_IO_PREPEND_KEYS){
        const Record *data=(const Record *)req->data;
        if(!data || req->bytes!=sizeof(Record)*n)return ERROR_INVALID_PARAMETER;
        for(const Record *p=data;p<data+n;++p){
            if(p->receipt_low || p->receipt_high || p->reserved)return ERROR_INVALID_DATA;
            if(p->type==KEY_EVENT){
                if(p->event.key.key_down>1 || !p->event.key.repeat)return ERROR_INVALID_DATA;
            }else if(p->type!=MOUSE_EVENT || p->event.mouse.x<0 || p->event.mouse.y<0)return ERROR_INVALID_DATA;
        }
        status=enqueue(q,data,n,TRUE);
    }else{
        BOOL consume=req->operation==CONSOLE_IO_READ_INPUT;
        AcquireSRWLockExclusive(&q->lock);
        n=min(q->count,n);
        if(consume && q->count==n && !ResetEvent(q->ready))status=GetLastError();
        else if(n){
            out->bytes=n*sizeof(Record);
            memcpy(out->data,q->keys,out->bytes);
            if(consume){q->count-=n;memmove(q->keys,q->keys+n,q->count*sizeof(Record));}
        }
        ReleaseSRWLockExclusive(&q->lock);
    }
    if(!status)out->state.count=n;
    return status;
}
DWORD mvdm_vm_input_return(Queue *q,uint32_t vm,uint64_t generation){
    if(!q->count)return 0;
    DWORD status=mvdm_vm_wake_return_input(vm,generation,q->keys,q->count);
    if(!status){ResetEvent(q->ready);q->count=0;}
    return status;
}
DWORD mvdm_vm_input_keys(Queue *q,const KEY_EVENT_RECORD *data,uint32_t count){
    Record batch[CONSOLE_IO_INPUT_CAPACITY];
    if(!data || !count || count>ARRAYSIZE(batch))return ERROR_INVALID_PARAMETER;
    for(unsigned i=0;i<count;i++)batch[i]=console_encode_key(&data[i]);
    return enqueue(q,batch,count,FALSE);
}
DWORD mvdm_vm_input_mouse(Queue *q,const MOUSE_EVENT_RECORD *event){
    Record item={.type=MOUSE_EVENT};
    if(event->dwMousePosition.X<0 || event->dwMousePosition.Y<0)return ERROR_INVALID_PARAMETER;
    memcpy(&item.event.mouse,event,sizeof *event);
    return enqueue(q,&item,1,FALSE);
}
static DWORD modifiers(unsigned flags,unsigned right){
    DWORD mask=(flags&3?SHIFT_PRESSED:0) | (flags&16?SCROLLLOCK_ON:0) |
        (flags&32?NUMLOCK_ON:0) | (flags&64?CAPSLOCK_ON:0);
    unsigned left=(flags>>8 & 3) | ((flags & ~right)>>2 & 3);
    return mask | (left&1?LEFT_CTRL_PRESSED:0) | (left&2?LEFT_ALT_PRESSED:0) |
        (right&4?RIGHT_CTRL_PRESSED:0) | (right&8?RIGHT_ALT_PRESSED:0);
}
static DWORD translate(mvdm_vm_input_job *job,const uint32_t *p,BOOL mouse){
    unsigned code=p[2],action=p[3];
    if(mouse){
        if(action>7 || p[4]>SHRT_MAX || p[5]>SHRT_MAX)return ERROR_INVALID_DATA;
        MOUSE_EVENT_RECORD ev={{(SHORT)p[4],(SHORT)p[5]},action,modifiers(p[6],p[6]>>16),code<2?MOUSE_MOVED:0};
        return mvdm_vm_input_mouse(job->input,&ev);
    }
    if(code>255 || action>2 || (action==2 && code) || p[4]>65535 || p[5]>65535 || p[6]>255)return ERROR_INVALID_DATA;
    KEY_EVENT_RECORD pair[2]={{action!=0,1,0,(WORD)(code&127)}};
    DWORD state=modifiers(p[5],p[6]),bit=0;
    WORD vk=0;
    switch(code){
    case 42:case 54:vk=VK_SHIFT;bit=SHIFT_PRESSED;break;
    case 29:case 157:vk=VK_CONTROL;bit=code==29?LEFT_CTRL_PRESSED:RIGHT_CTRL_PRESSED;break;
    case 56:case 184:vk=VK_MENU;bit=code==56?LEFT_ALT_PRESSED:RIGHT_ALT_PRESSED;break;
    }
    if(!action && !job->pressed[code])return ERROR_NOT_FOUND;
    if(!action || vk)pair->wVirtualKeyCode=action?vk:job->pressed[code];
    else{
        pair->wVirtualScanCode=(WORD)(p[4]>>8);pair->uChar.AsciiChar=(CHAR)p[4];
        if(!mvdm_cpu_access_current()->bios_key(pair))return ERROR_NO_UNICODE_TRANSLATION;
        pair->bKeyDown=TRUE;
    }
    pair->dwControlKeyState|=(action?state|bit:state&~bit) | (code>=128?ENHANCED_KEY:0);
    if(action==2){pair[1]=pair[0];pair[1].bKeyDown=FALSE;}
    DWORD status=mvdm_vm_input_keys(job->input,pair,action==2?2:1);
    if(!status && action!=2)job->pressed[code]=action?pair->wVirtualKeyCode:0;
    return status;
}
static DWORD route(mvdm_vm_rundown *group,uint32_t vm,uint32_t src,uint32_t size,BOOL mouse){
    uint32_t packet[7];uint64_t id;
    if(!group)return ERROR_NOT_READY;
    if(size!=sizeof packet)return ERROR_INVALID_PARAMETER;
    if(!mvdm_cpu_access_current()->copy_memory_from(src,(BYTE *)packet,size))return ERROR_INVALID_ADDRESS;
    memcpy(&id,packet,sizeof id);
    AcquireSRWLockExclusive(&group->lock);
    mvdm_vm_input_job *job=group->jobs;
    while(job && (job->token!=id || job->vm!=vm))job=job->next;
    DWORD status=!job?ERROR_NOT_FOUND:group->closing || job->finishing?ERROR_OPERATION_ABORTED:translate(job,packet,mouse);
    ReleaseSRWLockExclusive(&group->lock);
    return status;
}
DWORD mvdm_vm_input_bios_key_bop(mvdm_vm_rundown *g,uint32_t vm,uint32_t a,uint32_t n){return route(g,vm,a,n,FALSE);}
DWORD mvdm_vm_input_mouse_bop(mvdm_vm_rundown *g,uint32_t vm,uint32_t a,uint32_t n){return route(g,vm,a,n,TRUE);}
