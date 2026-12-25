#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/vm/mvdm_vm_notification_interface.h"
#define COMPAT_VM_ICA compat_guest_memory_cpu_access_current()
static WORD compat_vm_line=0xffff;
static BOOL compat_vm_enabled,compat_vm_asserted;
static uint64_t compat_vm_sent,compat_vm_seen;
static void compat_vm_signal_irq(void){
    if(!compat_vm_enabled || compat_vm_asserted || compat_vm_sent==compat_vm_seen)return;
    compat_vm_asserted=TRUE;
    COMPAT_VM_ICA->raise_interrupt(compat_vm_line>>3,compat_vm_line&7,1);
}
static void compat_vm_on_eoi(int number,int pending){
    COMPAT_VM_ICA->ica_lock();
    if(number==compat_vm_line && pending<=0){compat_vm_asserted=FALSE;compat_vm_signal_irq();}
    COMPAT_VM_ICA->ica_unlock();
}
DWORD compat_vm_notification_open(WORD *number){
    *number=0xffff;
    COMPAT_VM_ICA->ica_lock();
    DWORD status=ERROR_ALREADY_EXISTS;
    if(compat_vm_line==0xffff){
        WORD irq=COMPAT_VM_ICA->reserve_irq(&compat_vm_line,0xffff);
        status=ERROR_BUSY;
        if(irq!=0xffff){
            if(!COMPAT_VM_ICA->register_eoi(irq,compat_vm_on_eoi))COMPAT_VM_ICA->release_irq(&compat_vm_line,irq);
            else {*number=compat_vm_line=irq;status=0;}
        }
    }
    COMPAT_VM_ICA->ica_unlock();
    return status;
}
DWORD compat_vm_notification_close(void){
    DWORD status=0;
    COMPAT_VM_ICA->ica_lock();
    if(compat_vm_line!=0xffff){
        compat_vm_enabled=FALSE;
        if(compat_vm_asserted)COMPAT_VM_ICA->cancel_interrupt(compat_vm_line>>3,compat_vm_line&7);
        /* The EOI slot and IRQ reservation check different owners. */
        if(!COMPAT_VM_ICA->remove_eoi(compat_vm_line,compat_vm_on_eoi))status=ERROR_INVALID_STATE;
        if(!COMPAT_VM_ICA->release_irq(&compat_vm_line,compat_vm_line))status=ERROR_INVALID_STATE;
        compat_vm_seen=compat_vm_sent;compat_vm_line=0xffff;compat_vm_asserted=FALSE;
    }
    COMPAT_VM_ICA->ica_unlock();
    return status;
}
DWORD compat_vm_notification_snapshot(uint64_t *serial){
    if(compat_vm_line==0xffff)return ERROR_NOT_READY;
    if(serial)*serial=compat_vm_sent;
    return 0;
}
DWORD compat_vm_notification_post(void){
    if(compat_vm_line==0xffff)return ERROR_NOT_READY;
    if(compat_vm_sent==UINT64_MAX)return ERROR_ARITHMETIC_OVERFLOW;
    compat_vm_sent++;compat_vm_signal_irq();
    return 0;
}
DWORD compat_vm_notification_ready(void){
    COMPAT_VM_ICA->ica_lock();
    DWORD status=compat_vm_notification_snapshot(NULL);
    if(!status){compat_vm_enabled=TRUE;compat_vm_signal_irq();}
    COMPAT_VM_ICA->ica_unlock();
    return status;
}
DWORD compat_vm_notification_acknowledge(uint64_t serial){
    COMPAT_VM_ICA->ica_lock();
    DWORD status=compat_vm_notification_snapshot(NULL);
    if(!status){
        if(serial && serial>=compat_vm_seen && serial<=compat_vm_sent)compat_vm_seen=serial;
        else status=ERROR_INVALID_DATA;
    }
    COMPAT_VM_ICA->ica_unlock();
    return status;
}
