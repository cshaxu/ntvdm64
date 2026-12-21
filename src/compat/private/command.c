#include "compat/include/command_services.h"
#include "compat/include/command_process.h"
static const compat_command_services *provider;
static command_start_fn launch;
static void *owner;
BOOL compat_command_install(const compat_command_services *s)
{
    if(!s || !s->transform_environment || !s->acquire_vm || !s->release_location) {
        SetLastError(ERROR_INVALID_PARAMETER);return FALSE;
    }
    const void *old=InterlockedCompareExchangePointer((void *volatile *)&provider,(void *)s,NULL);
    if(old && old!=s){SetLastError(ERROR_ALREADY_INITIALIZED);return FALSE;}
    return TRUE;
}
const compat_command_services *compat_command_current_services(void){return provider;}
void compat_command_bind_start(command_start_fn fn,void *context){owner=context;launch=fn;}
DWORD compat_command_start_child(compat_command_child_request *request)
{
    if(!request)return ERROR_INVALID_PARAMETER;
    if(!launch)return ERROR_INVALID_STATE;
    request->error=0;request->created=FALSE;
    launch(owner,request);
    return request->created ? 0 : request->error ? request->error : ERROR_GEN_FAILURE;
}
#include "compat/include/mvdm_command_native_child.h"
#include "compat/include/host_context.h"
DWORD ntvdm_console_handle_kind(HANDLE);
BOOL opennt_command_create_process_a(LPCSTR app,LPSTR cmd,LPSECURITY_ATTRIBUTES pa,
    LPSECURITY_ATTRIBUTES ta,BOOL inherit,DWORD flags,LPVOID env,LPCSTR cwd,
    LPSTARTUPINFOA si,LPPROCESS_INFORMATION pi)
{
    STARTUPINFOA copy;
    compat_command_child_request r={.host=compat_host_context_current(),.application=app,
        .command=cmd,.process_attributes=pa,.thread_attributes=ta,.inherit=inherit,
        .flags=flags,.environment=env,.directory=cwd,.process=pi};
    r.startup=opennt_command_child_startup(si,&copy);
    if(!app && cmd && *cmd){
        char *mapped=mvdm_command_native_child_host_command();
        const char *directory=mvdm_command_native_child_directory();
        if(mapped)r.command=mapped;
        if(directory)r.directory=directory;
        r.service=mvdm_command_native_child_command_service(&r.service_tail);
        r.guest_directory=mvdm_command_native_child_guest_directory();
    }
    if(r.startup && (r.startup->dwFlags&STARTF_USESTDHANDLES)){
        r.streams[0]=r.startup->hStdInput;
        r.streams[1]=r.startup->hStdOutput;
        r.streams[2]=r.startup->hStdError;
    }else for(unsigned i=0;i<3;i++)r.streams[i]=GetStdHandle(STD_INPUT_HANDLE-i);
    for(unsigned i=0;i<3;i++)r.stream_kinds[i]=ntvdm_console_handle_kind(r.streams[i]);
    DWORD err=compat_command_start_child(&r);
    if(err)SetLastError(err);
    return !err;
}
