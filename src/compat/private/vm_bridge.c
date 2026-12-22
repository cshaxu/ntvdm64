#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/mvdm_vm_bridge.h"
#include "compat/include/mvdm_vm_command_entry.h"
#include "compat/include/mvdm_vm_ingress.h"
#include "compat/include/mvdm_vm_continuation_store.h"
#include "compat/include/mvdm_vm_io.h"
#include "compat/include/mvdm_vm_wake.h"
#include "compat/include/mvdm_vm_notification.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include <stdlib.h>
#define cpu mvdm_cpu_access_current()
static DWORD application(uint32_t vm,uint32_t address,uint32_t n,BOOL ack)
{
    uint32_t q[7],size;
    if(n!=sizeof(q))return ERROR_INVALID_PARAMETER;
    if(!cpu->copy_memory_from(address,(BYTE *)q,n))return ERROR_INVALID_ADDRESS;
    uint64_t id=q[0]|((uint64_t)q[1]<<32),ticket=q[2]|((uint64_t)q[3]<<32),found;
    if(ack)return mvdm_vm_continuation_ack_io(id,vm,ticket,q[6]);
    DWORD e=mvdm_vm_continuation_read_io(id,vm,&found,NULL,0,&size);
    if(e!=ERROR_INSUFFICIENT_BUFFER)return e;
    if(ticket && ticket!=found)return ERROR_NOT_FOUND;
    if(q[5]<size || !q[4]){
        memcpy(q+2,&found,sizeof(found));q[5]=size;
        return cpu->copy_memory_to(address,(BYTE *)q,n)?ERROR_INSUFFICIENT_BUFFER:ERROR_INVALID_ADDRESS;
    }
    BYTE *copy=malloc(size);
    if(!copy)return ERROR_NOT_ENOUGH_MEMORY;
    e=mvdm_vm_continuation_read_io(id,vm,&ticket,copy,size,&size);
    if(!e && ticket!=found)e=ERROR_NOT_FOUND;
    if(!e && !cpu->copy_memory_to(q[4],copy,size))e=ERROR_INVALID_ADDRESS;
    free(copy);return e;
}
static DWORD bios_read(uint32_t vm,uint32_t address,uint32_t n,uint32_t *value,uint64_t *repeat)
{
    uint32_t q[3];
    if(n!=sizeof(q))return ERROR_INVALID_PARAMETER;
    if(!cpu->copy_memory_from(address,(BYTE *)q,n))return ERROR_INVALID_ADDRESS;
    uint64_t gen=q[0]|((uint64_t)q[1]<<32);
    console_io_input key;
    for(;;){
        DWORD e=mvdm_vm_wake_read_input(vm,gen,&key,FALSE);
        if(e)return e;
        if(key.type==KEY_EVENT && key.event.key.key_down){
            BYTE ch=0;DWORD scan=key.event.key.scan;
            if(key.event.key.character){
                WCHAR wc=(WCHAR)key.event.key.character;BOOL used=FALSE;
                if(!WideCharToMultiByte(q[2],WC_NO_BEST_FIT_CHARS,&wc,1,(char *)&ch,1,NULL,&used)||used)return ERROR_NO_UNICODE_TRANSLATION;
            }else if(key.event.key.virtual_key>=VK_F1 && key.event.key.virtual_key<=VK_F12){
                DWORD f=key.event.key.virtual_key-VK_F1;
                DWORD mode=key.event.key.control&3?3:key.event.key.control&12?2:key.event.key.control&16?1:0;
                scan=f>=10?0x85+2*mode+f-10:(mode?0x54+(mode-1)*10:0x3b)+f;
            }
            *value=(scan<<8)|ch;*repeat=key.event.key.repeat;
        }
        mvdm_vm_wake_read_input(vm,gen,&key,TRUE);
        if(*repeat)return 0;
    }
}
void mvdm_vm_bridge_bop(uint32_t op,uint32_t lo,uint32_t hi,uint32_t vm,int ring0,mvdm_vm_bridge_result *r)
{
    uint64_t token=lo|((uint64_t)hi<<32),serial=0;
    DWORD e=ERROR_INVALID_FUNCTION;
    *r=(mvdm_vm_bridge_result){.value=0xffff};
    if(!ring0){r->status=ERROR_ACCESS_DENIED;return;}
    switch(op){
    case 0:{WORD irq;e=mvdm_vm_notification_open(&irq);if(!e)r->value=irq;break;}
    case 1:e=hi?ERROR_INVALID_PARAMETER:mvdm_vm_ingress_register(lo);break;
    case 2:cpu->ica_lock();e=mvdm_vm_notification_snapshot(&serial);cpu->ica_unlock();break;
    case 3:
        mvdm_vm_ingress_reset();mvdm_vm_continuation_retire(0,0);
        mvdm_vm_wake_reset();e=mvdm_vm_notification_close();break;
    case 4:e=mvdm_vm_wake_register(vm,token);break;
    case 5:
        if(!(e=mvdm_vm_wake_retire(vm,token)))mvdm_vm_continuation_retire(vm,token);
        break;
    case 6:{
        uint64_t latest;mvdm_vm_wake_identity w;
        cpu->ica_lock();
        e=mvdm_vm_notification_snapshot(&latest);
        if(!e && (!token || token>latest))e=ERROR_INVALID_DATA;
        if(!e){
            e=mvdm_vm_wake_take(&w);
            if(!e){serial=w.generation;r->value=w.vm;}
            else if(e==ERROR_NO_MORE_ITEMS){DWORD ack=mvdm_vm_notification_acknowledge(token);if(ack)e=ack;}
        }
        cpu->ica_unlock();break;}
    case 7:
        /* Command tokens return in EDX:EBX. Wake generations use ESI:EDX. */
        e=mvdm_vm_command_admit(vm,lo,hi,&serial);
        r->value=(uint32_t)serial;
        serial>>=32;
        break;
    case 8:{
        mvdm_vm_completion out;
        r->value=0;
        e=mvdm_vm_continuation_consume(token,vm,&out);
        if(!e){e=out.error;r->value=out.exit_code;serial=out.reentry;}
        break;}
    case 9:case 10:e=application(vm,lo,hi,op==10);break;
    case 11:e=mvdm_vm_input_bios_key_bop(mvdm_softpc_exit_rundown,vm,lo,hi);break;
    case 12:cpu->ica_lock();e=bios_read(vm,lo,hi,&r->value,&serial);cpu->ica_unlock();break;
    case 13:e=mvdm_vm_input_mouse_bop(mvdm_softpc_exit_rundown,vm,lo,hi);break;
    }
    r->status=e;r->serial_low=(uint32_t)serial;r->serial_high=(uint32_t)(serial>>32);
}
static void device(void)
{
    int ring0=cpu->protected_mode()&&!cpu->virtual_mode()&&!cpu->privilege();
    mvdm_vm_bridge_result result;
    mvdm_vm_bridge_bop(ring0?cpu->bop_operation():0,cpu->edx(),cpu->esi(),cpu->ebx(),ring0,&result);
    cpu->set_eax(result.status);cpu->set_ebx(result.value);
    cpu->set_edx(result.serial_low);cpu->set_esi(result.serial_high);cpu->set_carry(result.status!=0);
}
BOOL ntvdm_vm_services_initialize(void (**entry)(void))
{
    if(!entry){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    if(*entry!=device && *entry!=cpu->illegal_bop){SetLastError(ERROR_INVALID_STATE);return FALSE;}
    *entry=device;return TRUE;
}
