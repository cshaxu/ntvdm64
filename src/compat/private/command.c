#include "compat/include/mvdm_command_native_child.h"
#include "compat/include/host_context.h"

DWORD ntvdm_console_handle_kind(HANDLE);
static void *volatile services;
static struct {command_start_fn start;void *arg;} child_dispatch;
BOOL compat_command_install(const compat_command_services *ops)
{
    if(ops && ops->acquire_vm && ops->release_location && ops->transform_environment){
        void *prior=InterlockedCompareExchangePointer(&services,(void *)ops,NULL);
        if(!prior || prior==ops)return TRUE;
        SetLastError(ERROR_ALREADY_INITIALIZED);
    }else SetLastError(ERROR_INVALID_PARAMETER);
    return FALSE;
}
const compat_command_services *compat_command_current_services(void){return services;}
void compat_command_bind_start(command_start_fn fn,void *arg){child_dispatch.arg=arg;child_dispatch.start=fn;}
DWORD compat_command_start_child(compat_command_child_request *r)
{
    if(!r)return ERROR_INVALID_PARAMETER;
    if(!child_dispatch.start)return ERROR_INVALID_STATE;
    r->created=FALSE;r->error=ERROR_SUCCESS;
    child_dispatch.start(child_dispatch.arg,r);
    if(r->created)return ERROR_SUCCESS;
    return r->error?r->error:ERROR_GEN_FAILURE;
}
BOOL opennt_command_create_process_a(PCSTR app,PSTR cmd,LPSECURITY_ATTRIBUTES proc,LPSECURITY_ATTRIBUTES thread,
    BOOL inherit,DWORD flags,PVOID env,PCSTR dir,LPSTARTUPINFOA si,LPPROCESS_INFORMATION pi)
{
    STARTUPINFOA adjusted;
    si=opennt_command_child_startup(si,&adjusted);
    compat_command_child_request child={.application=app,.command=cmd,.environment=env,.directory=dir,
        .process_attributes=proc,.thread_attributes=thread,.inherit=inherit,.flags=flags,
        .startup=si,.process=pi,.host=compat_host_context_current()};
    if(!app && cmd && cmd[0])mvdm_command_native_child_apply(&child);
    if(si && (si->dwFlags&STARTF_USESTDHANDLES)){
        child.streams[0]=si->hStdInput;child.streams[1]=si->hStdOutput;child.streams[2]=si->hStdError;
    }else for(unsigned k=0;k<3;k++)child.streams[k]=GetStdHandle(STD_INPUT_HANDLE-k);
    for(unsigned k=0;k<3;k++)child.stream_kinds[k]=ntvdm_console_handle_kind(child.streams[k]);
    DWORD status=compat_command_start_child(&child);
    if(status)SetLastError(status);
    return status==0;
}
