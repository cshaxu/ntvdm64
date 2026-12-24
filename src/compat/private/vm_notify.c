#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/mvdm_vm_notification.h"
#define ICA mvdm_cpu_access_current()
static WORD line=0xffff;
static BOOL enabled,asserted;
static uint64_t sent,seen;
static void signal_irq(void){
    if(!enabled || asserted || sent==seen)return;
    asserted=TRUE;
    ICA->raise_interrupt(line>>3,line&7,1);
}
static void on_eoi(int number,int pending){
    ICA->ica_lock();
    if(number==line && pending<=0){asserted=FALSE;signal_irq();}
    ICA->ica_unlock();
}
DWORD mvdm_vm_notification_open(WORD *number){
    *number=0xffff;
    ICA->ica_lock();
    DWORD status=ERROR_ALREADY_EXISTS;
    if(line==0xffff){
        WORD irq=ICA->reserve_irq(&line,0xffff);
        status=ERROR_BUSY;
        if(irq!=0xffff){
            if(!ICA->register_eoi(irq,on_eoi))ICA->release_irq(&line,irq);
            else {*number=line=irq;status=0;}
        }
    }
    ICA->ica_unlock();
    return status;
}
DWORD mvdm_vm_notification_close(void){
    DWORD status=0;
    ICA->ica_lock();
    if(line!=0xffff){
        enabled=FALSE;
        if(asserted)ICA->cancel_interrupt(line>>3,line&7);
        /* The EOI slot and IRQ reservation check different owners. */
        if(!ICA->remove_eoi(line,on_eoi))status=ERROR_INVALID_STATE;
        if(!ICA->release_irq(&line,line))status=ERROR_INVALID_STATE;
        seen=sent;line=0xffff;asserted=FALSE;
    }
    ICA->ica_unlock();
    return status;
}
DWORD mvdm_vm_notification_snapshot(uint64_t *serial){
    if(line==0xffff)return ERROR_NOT_READY;
    if(serial)*serial=sent;
    return 0;
}
DWORD mvdm_vm_notification_post(void){
    if(line==0xffff)return ERROR_NOT_READY;
    if(sent==UINT64_MAX)return ERROR_ARITHMETIC_OVERFLOW;
    sent++;signal_irq();
    return 0;
}
DWORD mvdm_vm_notification_ready(void){
    ICA->ica_lock();
    DWORD status=mvdm_vm_notification_snapshot(NULL);
    if(!status){enabled=TRUE;signal_irq();}
    ICA->ica_unlock();
    return status;
}
DWORD mvdm_vm_notification_acknowledge(uint64_t serial){
    ICA->ica_lock();
    DWORD status=mvdm_vm_notification_snapshot(NULL);
    if(!status){
        if(serial && serial>=seen && serial<=sent)seen=serial;
        else status=ERROR_INVALID_DATA;
    }
    ICA->ica_unlock();
    return status;
}
