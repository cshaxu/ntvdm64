#include "compat/include/mvdm_vm_notification.h"
#include "compat/include/mvdm_cpu_access.h"
static struct {WORD irq; BOOL open,ready,pending; uint64_t serial,ack;} pic;
#define cpu mvdm_cpu_access_current()
static void raise_pending(void)
{
    if(pic.ready && !pic.pending && pic.serial!=pic.ack){
        pic.pending=TRUE;cpu->raise_interrupt(pic.irq/8,pic.irq%8,1);
    }
}
static void acknowledged(int irq,int remaining)
{
    cpu->ica_lock();
    if(pic.open && irq==pic.irq && remaining<=0){pic.pending=FALSE;raise_pending();}
    cpu->ica_unlock();
}
DWORD mvdm_vm_notification_open(WORD *irq)
{
    DWORD rc=0;*irq=0xffff;
    cpu->ica_lock();
    if(pic.open)rc=ERROR_ALREADY_EXISTS;
    else if((pic.irq=cpu->reserve_irq(&pic,0xffff))==0xffff)rc=ERROR_BUSY;
    else if(!cpu->register_eoi(pic.irq,acknowledged)){cpu->release_irq(&pic,pic.irq);rc=ERROR_BUSY;}
    else {*irq=pic.irq;pic.open=TRUE;}
    cpu->ica_unlock();return rc;
}
DWORD mvdm_vm_notification_close(void)
{
    DWORD rc=0;
    cpu->ica_lock();
    if(pic.open){
        pic.ready=FALSE;
        if(pic.pending)cpu->cancel_interrupt(pic.irq/8,pic.irq%8);
        if(!cpu->remove_eoi(pic.irq,acknowledged)||!cpu->release_irq(&pic,pic.irq))rc=ERROR_INVALID_STATE;
        pic.open=pic.pending=FALSE;pic.ack=pic.serial;
    }
    cpu->ica_unlock();return rc;
}
DWORD mvdm_vm_notification_ready(void)
{
    cpu->ica_lock();
    DWORD rc=pic.open?0:ERROR_NOT_READY;
    if(!rc){pic.ready=TRUE;raise_pending();}
    cpu->ica_unlock();return rc;
}
DWORD mvdm_vm_notification_acknowledge(uint64_t n)
{
    cpu->ica_lock();
    DWORD rc=!pic.open?ERROR_NOT_READY:(!n||n<pic.ack||n>pic.serial)?ERROR_INVALID_DATA:0;
    if(!rc)pic.ack=n;
    cpu->ica_unlock();return rc;
}
DWORD mvdm_vm_notification_snapshot(uint64_t *out)
{
    if(!pic.open)return ERROR_NOT_READY;
    if(out)*out=pic.serial;
    return 0;
}
DWORD mvdm_vm_notification_post(void)
{
    if(!pic.open)return ERROR_NOT_READY;
    if(pic.serial==UINT64_MAX)return ERROR_ARITHMETIC_OVERFLOW;
    ++pic.serial;raise_pending();return 0;
}
