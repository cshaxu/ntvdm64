#include "compat/vm/mvdm_vm_bridge_interface.h"
#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/vm/mvdm_vm_command_entry_interface.h"
#include "compat/vm/mvdm_vm_ingress_interface.h"
#include "compat/vm/mvdm_vm_notification_interface.h"
#include "compat/vm/mvdm_vm_continuation_store_interface.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/vm/mvdm_vm_wake_interface.h"
#include "compat/vm/mvdm_vm_io_interface.h"
#include <stdlib.h>
#define COMPAT_VM_CPU compat_guest_memory_cpu_access_current()

static DWORD compat_vm_transfer(uint32_t vm,uint32_t address,uint32_t size,BOOL acknowledge){
    struct {uint32_t id[2],receipt[2],buffer,capacity,error;} block;
    if(size!=sizeof block)return ERROR_INVALID_PARAMETER;
    if(!COMPAT_VM_CPU->copy_memory_from(address,(BYTE *)&block,size))return ERROR_INVALID_ADDRESS;
    uint64_t id,receipt,expected;
    memcpy(&id,block.id,8);memcpy(&receipt,block.receipt,8);
    if(acknowledge)return compat_vm_continuation_ack_io(id,vm,receipt,block.error);
    uint32_t bytes;
    DWORD status=compat_vm_continuation_read_io(id,vm,&expected,NULL,0,&bytes);
    if(status!=ERROR_INSUFFICIENT_BUFFER)return status;
    if(receipt && receipt!=expected)return ERROR_NOT_FOUND;
    if(!block.buffer || block.capacity<bytes){
        block.capacity=bytes;
        memcpy(block.receipt,&expected,8);
        return COMPAT_VM_CPU->copy_memory_to(address,(BYTE *)&block,size)?status:ERROR_INVALID_ADDRESS;
    }
    BYTE *data=malloc(bytes);
    if(!data)return ERROR_NOT_ENOUGH_MEMORY;
    status=compat_vm_continuation_read_io(id,vm,&receipt,data,bytes,&bytes);
    if(!status){
        if(receipt!=expected)status=ERROR_NOT_FOUND;
        else if(!COMPAT_VM_CPU->copy_memory_to(block.buffer,data,bytes))status=ERROR_INVALID_ADDRESS;
    }
    free(data);
    return status;
}
static DWORD compat_vm_returned_key(uint32_t vm,uint32_t address,uint32_t size,uint32_t *ax,uint64_t *repeat){
    uint32_t packet[3];
    uint64_t gen;
    if(size!=sizeof packet)return ERROR_INVALID_PARAMETER;
    if(!COMPAT_VM_CPU->copy_memory_from(address,(BYTE *)packet,size))return ERROR_INVALID_ADDRESS;
    memcpy(&gen,packet,8);
    do{
        compat_console_io_input in;
        DWORD status=compat_vm_wake_read_input(vm,gen,&in,FALSE);
        if(status)return status;
        if(in.type==KEY_EVENT && in.event.key.key_down){
            DWORD vk=in.event.key.virtual_key,scan=in.event.key.scan,mods=in.event.key.control;
            WCHAR ch=(WCHAR)in.event.key.character;
            BYTE byte=0;
            if(in.event.key.character){
                BOOL loss=FALSE;
                if(!WideCharToMultiByte(packet[2],WC_NO_BEST_FIT_CHARS,&ch,1,(char *)&byte,1,NULL,&loss) || loss)
                    return ERROR_NO_UNICODE_TRANSLATION;
            }else if(vk>=VK_F1 && vk<=VK_F12){
                static const BYTE base[]={0x3b,0x54,0x5e,0x68};
                unsigned m=(mods&3)?3:(mods&12)?2:(mods&16)?1:0;
                scan=vk>=VK_F11?0x85+m*2+vk-VK_F11:base[m]+vk-VK_F1;
            }
            *ax=(scan<<8)+byte;*repeat=in.event.key.repeat;
        }
        compat_vm_wake_read_input(vm,gen,&in,TRUE);
    }while(!*repeat);
    return 0;
}
static DWORD compat_vm_poll_wake(uint64_t token,uint32_t *vm,uint64_t *generation){
    compat_vm_wake_identity id;
    uint64_t newest;
    DWORD status=compat_vm_notification_snapshot(&newest);
    if(status)return status;
    if(!token || token>newest)return ERROR_INVALID_DATA;
    status=compat_vm_wake_take(&id);
    if(!status){*vm=id.vm;*generation=id.generation;}
    if(status!=ERROR_NO_MORE_ITEMS)return status;
    DWORD ack=compat_vm_notification_acknowledge(token);
    return ack?ack:status;
}
void compat_vm_bridge_bop(uint32_t op,uint32_t a,uint32_t b,uint32_t vm,int privileged,compat_vm_bridge_result *out){
    uint64_t id=((uint64_t)b<<32)+a,extra=0;
    DWORD rc=ERROR_ACCESS_DENIED;
    uint32_t value=0xffff;
    WORD irq;
    compat_vm_completion result;
    if(privileged)switch(op){
    case 0:rc=compat_vm_notification_open(&irq);if(!rc)value=irq;break;
    case 1:rc=b?ERROR_INVALID_PARAMETER:compat_vm_ingress_register(a);break;
    case 2:case 6:case 12:
        COMPAT_VM_CPU->ica_lock();
        rc=op==2?compat_vm_notification_snapshot(&extra):op==6?compat_vm_poll_wake(id,&value,&extra):compat_vm_returned_key(vm,a,b,&value,&extra);
        COMPAT_VM_CPU->ica_unlock();break;
    case 3:
        compat_vm_ingress_reset();compat_vm_continuation_retire(0,0);
        compat_vm_wake_reset();rc=compat_vm_notification_close();break;
    case 4:rc=compat_vm_wake_register(vm,id);break;
    case 5:
        COMPAT_VM_CPU->ica_lock();
        rc=compat_vm_wake_retire(vm,id);
        if(!rc)compat_vm_continuation_retire(vm,id);
        COMPAT_VM_CPU->ica_unlock();break;
    case 7:rc=compat_vm_command_admit(vm,a,b,&extra);value=(uint32_t)extra;extra>>=32;break;
    case 8:
        rc=compat_vm_continuation_consume(id,vm,&result);
        value=rc?0:result.exit_code;
        if(!rc){extra=result.reentry;rc=result.error;}
        break;
    case 9:case 10:rc=compat_vm_transfer(vm,a,b,op==10);break;
    case 11:rc=compat_vm_input_bios_key_bop(compat_worker_exit_rundown,vm,a,b);break;
    case 13:rc=compat_vm_input_mouse_bop(compat_worker_exit_rundown,vm,a,b);break;
    default:rc=ERROR_INVALID_FUNCTION;
    }
    *out=(compat_vm_bridge_result){rc,value,(uint32_t)extra,(uint32_t)(extra>>32)};
}
static void compat_vm_invoke_vm(void){
    const compat_guest_memory_cpu_access *c=COMPAT_VM_CPU;
    int kernel=c->protected_mode() && !c->virtual_mode() && c->privilege()==0;
    compat_vm_bridge_result out;
    compat_vm_bridge_bop(kernel?c->bop_operation():0,c->edx(),c->esi(),c->ebx(),kernel,&out);
    c->set_eax(out.status);c->set_ebx(out.value);
    c->set_edx(out.serial_low);c->set_esi(out.serial_high);c->set_carry(out.status!=0);
}
BOOL compat_vm_services_initialize(void (**slot)(void)){
    if(slot && (*slot==compat_vm_invoke_vm || *slot==COMPAT_VM_CPU->illegal_bop)){*slot=compat_vm_invoke_vm;return TRUE;}
    SetLastError(slot?ERROR_INVALID_STATE:ERROR_INVALID_PARAMETER);
    return FALSE;
}
