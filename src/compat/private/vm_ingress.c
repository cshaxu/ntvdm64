#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/mvdm_vm_ingress.h"
#include "compat/include/mvdm_vm_capture.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/include/mvdm_vm_command_entry.h"
#include "compat/include/mvdm_vm_notification.h"
#include "compat/include/mvdm_command_native_child.h"
static DWORD callback;
static mvdm_vm_command_submit submit;
static void *target;
DWORD mvdm_vm_ingress_register(uint32_t address)
{
    if(!address || !mvdm_softpc_exit_rundown)return ERROR_NOT_READY;
    if(callback)return ERROR_ALREADY_EXISTS;
    DWORD error=mvdm_vm_notification_ready();
    if(!error)callback=address;
    return error;
}
void mvdm_vm_ingress_reset(void){callback=0;}
int mvdm_vm_command_enter(BOOL child)
{
    const mvdm_cpu_access *cpu=mvdm_cpu_access_current();
    if(!callback || !cpu->virtual_mode())return 0;
    if(child && mvdm_command_native_child_is_dos(cpu->ds(),(WORD)cpu->esi(),cpu->es()))return 0;
    ULONG address[2]={LOWORD(callback),HIWORD(callback)};
    cpu->call_far(address);return 1;
}
void mvdm_vm_command_bind(mvdm_vm_command_submit fn,void *ctx){submit=fn;target=ctx;}
DWORD mvdm_vm_command_admit(uint32_t vm,uint32_t address,uint32_t n,uint64_t *token)
{
    mvdm_command_capture *capture=NULL;
    mvdm_command_capture_view view;
    ntvdm_vm_text *text=NULL;
    ntvdm_command_launch *launch=NULL;
    HANDLE defaults[]={GetStdHandle(STD_INPUT_HANDLE),GetStdHandle(STD_OUTPUT_HANDLE),GetStdHandle(STD_ERROR_HANDLE)};
    *token=0;
    DWORD e=mvdm_vm_command_snapshot(address,n,&capture,&text);
    if(!e && !mvdm_command_capture_read(capture,&view))e=ERROR_INVALID_DATA;
    if(!e)e=ntvdm_command_launch_prepare_guest(&view,defaults,&launch);
    mvdm_command_capture_destroy(capture);
    if(!e)e=submit?submit(target,vm,launch,text,token):ERROR_INVALID_PARAMETER;
    if(e){ntvdm_command_launch_destroy(launch);ntvdm_vm_text_destroy(text);}
    return e;
}
