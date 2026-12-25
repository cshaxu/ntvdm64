#include "compat/vm/mvdm_vm_ingress_interface.h"
#include "compat/vm/mvdm_vm_command_entry_interface.h"
#include "compat/vm/mvdm_vm_notification_interface.h"
#include "compat/vm/mvdm_vm_capture_interface.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/guest-memory/mvdm_cpu_access_interface.h"

static struct {compat_vm_command_submit send; void *context; uint32_t entry;} compat_vm_gate;
void compat_vm_command_bind(compat_vm_command_submit send,void *context){compat_vm_gate.send=send;compat_vm_gate.context=context;}
void compat_vm_ingress_reset(void){compat_vm_gate.entry=0;}
DWORD compat_vm_ingress_register(uint32_t farptr){
    if(!compat_worker_exit_rundown || !farptr)return ERROR_NOT_READY;
    if(compat_vm_gate.entry)return ERROR_ALREADY_EXISTS;
    DWORD status=compat_vm_notification_ready();
    if(!status)compat_vm_gate.entry=farptr;
    return status;
}
int compat_vm_command_enter(BOOL nested){
    if(!compat_vm_gate.entry)return 0;
    const compat_guest_memory_cpu_access *c=compat_guest_memory_cpu_access_current();
    if(!c->virtual_mode() || (nested && compat_command_native_child_is_dos(c->ds(),LOWORD(c->esi()),c->es())))return 0;
    ULONG dest[]={LOWORD(compat_vm_gate.entry),HIWORD(compat_vm_gate.entry)};
    c->call_far(dest);
    return 1;
}
DWORD compat_vm_command_admit(uint32_t vm,uint32_t src,uint32_t size,uint64_t *id){
    compat_command_capture_view command;
    compat_command_capture *packet=NULL;
    compat_command_launch *job=NULL;
    compat_vm_text *screen=NULL;
    *id=0;
    DWORD rc=compat_vm_command_snapshot(src,size,&packet,&screen);
    if(!rc){
        HANDLE std[]={GetStdHandle(STD_INPUT_HANDLE),GetStdHandle(STD_OUTPUT_HANDLE),GetStdHandle(STD_ERROR_HANDLE)};
        rc=compat_command_capture_read(packet,&command)?compat_vm_command_launch_prepare_guest(&command,std,&job):ERROR_INVALID_DATA;
    }
    compat_command_capture_destroy(packet);
    if(!rc)rc=compat_vm_gate.send?compat_vm_gate.send(compat_vm_gate.context,vm,job,screen,id):ERROR_INVALID_PARAMETER;
    if(rc){compat_vm_text_destroy(screen);compat_command_launch_destroy(job);}
    return rc;
}
