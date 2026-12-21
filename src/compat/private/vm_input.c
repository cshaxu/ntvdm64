#include "compat/include/mvdm_vm_io.h"
#include "compat/include/mvdm_vm_wake.h"
#include "compat/include/mvdm_cpu_access.h"
static DWORD append(mvdm_vm_input *input,const console_io_input *wire,uint32_t count)
{
    AcquireSRWLockExclusive(&input->lock);
    DWORD rc=0;
    if(count>ARRAYSIZE(input->keys)-input->count)rc=ERROR_NOT_ENOUGH_MEMORY;
    else if(!SetEvent(input->ready))rc=GetLastError();
    else {memcpy(input->keys+input->count,wire,count*sizeof(*wire));input->count+=count;}
    ReleaseSRWLockExclusive(&input->lock);return rc;
}
DWORD mvdm_vm_input_pending(mvdm_vm_input *input,BOOL *pending)
{
    if(!input || !pending)return ERROR_INVALID_PARAMETER;
    AcquireSRWLockShared(&input->lock);*pending=input->count!=0;ReleaseSRWLockShared(&input->lock);
    return 0;
}
DWORD mvdm_vm_input_return(mvdm_vm_input *input,uint32_t vm,uint64_t gen)
{
    if(!input->count)return 0;
    DWORD rc=mvdm_vm_wake_return_input(vm,gen,input->keys,input->count);
    if(!rc){input->count=0;ResetEvent(input->ready);}
    return rc;
}
DWORD mvdm_vm_input_keys(mvdm_vm_input *input,const KEY_EVENT_RECORD *keys,uint32_t n)
{
    if(!keys || !n || n>CONSOLE_IO_INPUT_CAPACITY)return ERROR_INVALID_PARAMETER;
    console_io_input wire[CONSOLE_IO_INPUT_CAPACITY];
    for(uint32_t i=0;i<n;i++){
        const KEY_EVENT_RECORD *k=&keys[i];
        wire[i]=(console_io_input){KEY_EVENT,0,k->dwControlKeyState,k->wRepeatCount,k->wVirtualKeyCode,
            k->wVirtualScanCode,k->uChar.UnicodeChar,!!k->bKeyDown};
    }
    return append(input,wire,n);
}
DWORD mvdm_vm_input_mouse(mvdm_vm_input *input,const MOUSE_EVENT_RECORD *m)
{
    if(m->dwMousePosition.X<0 || m->dwMousePosition.Y<0)return ERROR_INVALID_PARAMETER;
    console_io_input r={.type=MOUSE_EVENT,.flags=m->dwEventFlags,.buttons=m->dwButtonState,
        .x=m->dwMousePosition.X,.y=m->dwMousePosition.Y,.control=m->dwControlKeyState};
    return append(input,&r,1);
}
static DWORD controls(DWORD flags,DWORD ext)
{
    DWORD c=0;
    if(flags&3)c|=SHIFT_PRESSED;
    if((flags&0x104)||(ext&4)){if(ext&4)c|=RIGHT_CTRL_PRESSED;if((flags&256)||!(ext&4))c|=LEFT_CTRL_PRESSED;}
    if((flags&0x208)||(ext&8)){if(ext&8)c|=RIGHT_ALT_PRESSED;if((flags&512)||!(ext&8))c|=LEFT_ALT_PRESSED;}
    if(flags&16)c|=SCROLLLOCK_ON;
    if(flags&32)c|=NUMLOCK_ON;
    if(flags&64)c|=CAPSLOCK_ON;
    return c;
}
static DWORD key_event(mvdm_vm_input_job *job,uint32_t *q)
{
    uint32_t scan=q[2],mode=q[3],bios=q[4];
    if(scan>255 || mode>2 || bios>65535 || q[5]>65535 || q[6]>255 || (mode==2 && scan))return ERROR_INVALID_DATA;
    WORD *held=&job->pressed[scan];
    KEY_EVENT_RECORD k[2]={{mode!=0,1,0,(WORD)(scan&127)}};
    DWORD shift=controls(q[5],q[6]),mask=0;
    switch(scan){
    case 0x2a:case 0x36:mask=SHIFT_PRESSED;k->wVirtualKeyCode=VK_SHIFT;break;
    case 0x1d:case 0x9d:mask=scan==0x1d?LEFT_CTRL_PRESSED:RIGHT_CTRL_PRESSED;k->wVirtualKeyCode=VK_CONTROL;break;
    case 0x38:case 0xb8:mask=scan==0x38?LEFT_ALT_PRESSED:RIGHT_ALT_PRESSED;k->wVirtualKeyCode=VK_MENU;break;
    }
    if(!mode){
        if(!*held)return ERROR_NOT_FOUND;
        k->wVirtualKeyCode=*held;
    }else if(!mask){
        k->wVirtualScanCode=(WORD)(bios>>8);k->uChar.AsciiChar=(CHAR)bios;
        if(!mvdm_cpu_access_current()->bios_key(k))return ERROR_NO_UNICODE_TRANSLATION;
        k->bKeyDown=TRUE;
    }
    k->dwControlKeyState|=(mode?shift|mask:shift&~mask)|(scan&128?ENHANCED_KEY:0);
    if(mode==2){k[1]=*k;k[1].bKeyDown=FALSE;}
    DWORD rc=mvdm_vm_input_keys(job->input,k,mode==2?2:1);
    if(!rc && mode!=2)*held=mode?k->wVirtualKeyCode:0;
    return rc;
}
static DWORD deliver(mvdm_vm_rundown *owner,uint32_t vm,uint32_t addr,uint32_t bytes,BOOL mouse)
{
    uint32_t q[7];
    if(!owner)return ERROR_NOT_READY;
    if(bytes!=sizeof(q))return ERROR_INVALID_PARAMETER;
    if(!mvdm_cpu_access_current()->copy_memory_from(addr,(BYTE *)q,sizeof(q)))return ERROR_INVALID_ADDRESS;
    uint64_t token=q[0]|((uint64_t)q[1]<<32);
    AcquireSRWLockExclusive(&owner->lock);
    DWORD rc=ERROR_NOT_FOUND;
    for(mvdm_vm_input_job *j=owner->jobs;j;j=j->next){
        if(j->vm!=vm || j->token!=token)continue;
        if(owner->closing || j->finishing)rc=ERROR_OPERATION_ABORTED;
        else if(!mouse)rc=key_event(j,q);
        else if(q[4]>32767 || q[5]>32767 || q[3]>7)rc=ERROR_INVALID_DATA;
        else {
            MOUSE_EVENT_RECORD m={{(SHORT)q[4],(SHORT)q[5]},q[3],controls(q[6],q[6]>>16),q[2]&~1u?0:MOUSE_MOVED};
            rc=mvdm_vm_input_mouse(j->input,&m);
        }
        break;
    }
    ReleaseSRWLockExclusive(&owner->lock);return rc;
}
DWORD mvdm_vm_input_mouse_bop(mvdm_vm_rundown *o,uint32_t v,uint32_t a,uint32_t n){return deliver(o,v,a,n,TRUE);}
DWORD mvdm_vm_input_bios_key_bop(mvdm_vm_rundown *o,uint32_t v,uint32_t a,uint32_t n){return deliver(o,v,a,n,FALSE);}
