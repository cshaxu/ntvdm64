#include "compat/include/mvdm_vm_ingress.h"
#include "compat/include/mvdm_vm_command_entry.h"
#include "compat/include/mvdm_vm_notification.h"
#include "compat/include/mvdm_vm_capture.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/include/mvdm_cpu_access.h"

static struct {mvdm_vm_command_submit send; void *context; uint32_t entry;} gate;
void mvdm_vm_command_bind(mvdm_vm_command_submit send,void *context){gate.send=send;gate.context=context;}
void mvdm_vm_ingress_reset(void){gate.entry=0;}
DWORD mvdm_vm_ingress_register(uint32_t farptr){
    if(!mvdm_softpc_exit_rundown || !farptr)return ERROR_NOT_READY;
    if(gate.entry)return ERROR_ALREADY_EXISTS;
    DWORD status=mvdm_vm_notification_ready();
    if(!status)gate.entry=farptr;
    return status;
}
int mvdm_vm_command_enter(BOOL nested){
    if(!gate.entry)return 0;
    const mvdm_cpu_access *c=mvdm_cpu_access_current();
    if(!c->virtual_mode() || (nested && mvdm_command_native_child_is_dos(c->ds(),LOWORD(c->esi()),c->es())))return 0;
    ULONG dest[]={LOWORD(gate.entry),HIWORD(gate.entry)};
    c->call_far(dest);
    return 1;
}
DWORD mvdm_vm_command_admit(uint32_t vm,uint32_t src,uint32_t size,uint64_t *id){
    mvdm_command_capture_view command;
    mvdm_command_capture *packet=NULL;
    ntvdm_command_launch *job=NULL;
    ntvdm_vm_text *screen=NULL;
    *id=0;
    DWORD rc=mvdm_vm_command_snapshot(src,size,&packet,&screen);
    if(!rc){
        HANDLE std[]={GetStdHandle(STD_INPUT_HANDLE),GetStdHandle(STD_OUTPUT_HANDLE),GetStdHandle(STD_ERROR_HANDLE)};
        rc=mvdm_command_capture_read(packet,&command)?ntvdm_command_launch_prepare_guest(&command,std,&job):ERROR_INVALID_DATA;
    }
    mvdm_command_capture_destroy(packet);
    if(!rc)rc=gate.send?gate.send(gate.context,vm,job,screen,id):ERROR_INVALID_PARAMETER;
    if(rc){ntvdm_vm_text_destroy(screen);ntvdm_command_launch_destroy(job);}
    return rc;
}
