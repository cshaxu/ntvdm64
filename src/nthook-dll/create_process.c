#include "intercept.h"
#include "lib-win32/process-hook/startup_hooks.h"
#include "lib-win32/process-hook/helper.h"
#include "lib-win32/process-launch/child.h"
#include "lib-win32/process-image/native_image.h"
#include "lib-win32/rpc/local_binding.h"
#include "common/rpc/management.h"
#include "common/base_srv/scope.h"
#include <wchar.h>
typedef BOOL (WINAPI *create_process_a_fn)(LPCSTR,LPSTR,LPSECURITY_ATTRIBUTES,
    LPSECURITY_ATTRIBUTES,BOOL,DWORD,LPVOID,LPCSTR,LPSTARTUPINFOA,LPPROCESS_INFORMATION);
static process_hook_create_w create_w;
static create_process_a_fn create_a;
static __declspec(thread) unsigned entering;
typedef struct {
    PWSTR scratch,command;
    char launcher[MAX_PATH*2];
} projection;
/* Observation failure must not turn a created child into a failed launch. */
static void observe_created(HANDLE child,DWORD flags)
{
    broker_rpc_scope scope={0};common_rpc_management client={0};
    uint64_t identity=0;
    if(!broker_rpc_capture_scope(&scope))return;
    if(common_rpc_bind_local(scope.endpoint,&client.binding)!=RPC_S_OK)return;
    client.process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,GetCurrentProcessId());
    if(client.process)(void)common_rpc_observe_native_creation_bounded(&client,child,flags,&identity);
    if(client.process)CloseHandle(client.process);
    RpcBindingFree(&client.binding);
}
static BOOL encode(PCWSTR input,PSTR output,int capacity)
{
    BOOL lossy=FALSE;
    return WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,input,-1,output,capacity,NULL,&lossy) && !lossy;
}
/* Only image-selection fields are converted. Native startup, environment,
 * directory and security parameters keep their original A/W semantics.
 * Scratch holds resolution, token copy and decoded inputs; after formatting,
 * the same storage can hold the ANSI redirected command. */
static DWORD project(BOOL wide,const void *application,const void *command,DWORD flags,projection *p)
{
    if(flags&(CREATE_NEW_CONSOLE|DETACHED_PROCESS|CREATE_NO_WINDOW))return 0;
    size_t a=wide ? 0 : strnlen_s(application,32766);
    size_t c=wide ? 0 : strnlen_s(command,32766);
    size_t n=wide ? wcsnlen_s(application ? application : command,NTHOOK_COMMAND_CAPACITY) : (application ? a : c);
    if(!n || n>=NTHOOK_COMMAND_CAPACITY)return 0;
    size_t chars=NTHOOK_COMMAND_CAPACITY+n+5+(wide ? 0 : a+c+2);
    p->scratch=LocalAlloc(LMEM_FIXED,chars*sizeof(WCHAR));
    if(!p->scratch)return wide ? 0 : ERROR_NOT_ENOUGH_MEMORY;
    PCWSTR app=application,line=command;
    if(!wide) {
        PWSTR decoded=p->scratch+NTHOOK_COMMAND_CAPACITY+n+5;
        if(application && !MultiByteToWideChar(CP_ACP,0,application,-1,decoded,(int)a+1))return ERROR_INVALID_PARAMETER;
        if(command && !MultiByteToWideChar(CP_ACP,0,command,-1,decoded+a+1,(int)c+1))return ERROR_INVALID_PARAMETER;
        app=application ? decoded : NULL;line=command ? decoded+a+1 : NULL;
    }
    PCWSTR tail=nthook_image_tail(app,line,p->scratch),launcher=nthook_process_context.launcher;
    if(!tail || !nthook_legacy_image(p->scratch,flags))return 0;
    chars=wcslen(launcher)+wcslen(p->scratch)+wcslen(tail)+7;
    if(chars>32767)return ERROR_FILENAME_EXCED_RANGE;
    p->command=LocalAlloc(LMEM_FIXED,chars*sizeof(WCHAR));
    if(!p->command)return ERROR_NOT_ENOUGH_MEMORY;
    swprintf_s(p->command,chars,L"\"%ls\" \"%ls\" %ls",launcher,p->scratch,tail);
    if(!wide && (!encode(launcher,p->launcher,sizeof(p->launcher)) ||
        !encode(p->command,(PSTR)p->scratch,NTHOOK_COMMAND_CAPACITY*sizeof(WCHAR))))
        return ERROR_NO_UNICODE_TRANSLATION;
    return 0;
}
/* Only a new, unreturned child belongs to this transaction. */
static BOOL complete(projection *p,BOOL created,DWORD error,DWORD flags,PROCESS_INFORMATION *child)
{
    BOOL redirected=p->command!=NULL;
    LocalFree(p->command);LocalFree(p->scratch);
    if(created) {
        DWORD saved=error,machine,subsystem=0;
        BOOL launcher=FALSE;
        nthook_context context=nthook_process_context;
        context.creation_flags=redirected ? flags&NATIVE_HOOK_CREATION_FLAGS : 0;
        error=nthook_launcher_target(child->hProcess,&context,&launcher);
        launcher=launcher || redirected;
        if(!launcher && (win32_native_process_image(child->hProcess,&machine,&subsystem) ||
            subsystem!=IMAGE_SUBSYSTEM_WINDOWS_CUI ||
            flags&(CREATE_NEW_CONSOLE|DETACHED_PROCESS|CREATE_NO_WINDOW)))
            context.frontend=context.execution=NULL;
        if(!error)error=nthook_install(child->hProcess,&context,
            launcher ? NATIVE_HOOK_LAUNCHER : NATIVE_HOOK_INTERCEPT);
        if(!error)observe_created(child->hProcess,flags);
        error=win32_process_commit(child,error,!(flags&CREATE_SUSPENDED));
        created=!error;
        if(created)error=saved;
    }
    --entering;SetLastError(error);return created;
}
static BOOL WINAPI hooked_w(LPCWSTR application,LPWSTR command,
    LPSECURITY_ATTRIBUTES pa,LPSECURITY_ATTRIBUTES ta,BOOL inherit,DWORD flags,
    LPVOID environment,LPCWSTR directory,LPSTARTUPINFOW startup,LPPROCESS_INFORMATION process)
{
    if(entering || !process || !startup || flags&(DEBUG_PROCESS|DEBUG_ONLY_THIS_PROCESS))
        return create_w(application,command,pa,ta,inherit,flags,environment,directory,startup,process);
    ++entering;
    projection p={0};BOOL created=FALSE;
    DWORD error=project(TRUE,application,command,flags,&p);
    LocalFree(p.scratch);p.scratch=NULL;
    if(!error) {
        created=create_w(p.command ? nthook_process_context.launcher : application,
            p.command ? p.command : command,pa,ta,inherit,flags|CREATE_SUSPENDED,environment,directory,startup,process);
        error=GetLastError();
    }
    return complete(&p,created,error,flags,process);
}
static BOOL WINAPI hooked_a(LPCSTR application,LPSTR command,
    LPSECURITY_ATTRIBUTES pa,LPSECURITY_ATTRIBUTES ta,BOOL inherit,DWORD flags,
    LPVOID environment,LPCSTR directory,LPSTARTUPINFOA startup,LPPROCESS_INFORMATION process)
{
    if(entering || !process || !startup || flags&(DEBUG_PROCESS|DEBUG_ONLY_THIS_PROCESS))
        return create_a(application,command,pa,ta,inherit,flags,environment,directory,startup,process);
    ++entering;
    projection p={0};BOOL created=FALSE;
    DWORD error=project(FALSE,application,command,flags,&p);
    if(!error) {
        created=create_a(p.command ? p.launcher : application,p.command ? (PSTR)p.scratch : command,
            pa,ta,inherit,flags|CREATE_SUSPENDED,environment,directory,startup,process);
        error=GetLastError();
    }
    return complete(&p,created,error,flags,process);
}
LONG nthook_attach(void)
{
    create_w=CreateProcessW;create_a=CreateProcessA;
    DWORD error=process_hook_startup_begin();
    if(!error)error=process_hook_startup_attach(&create_w,(void *)hooked_w);
    if(!error)error=process_hook_startup_attach(&create_a,(void *)hooked_a);
    if(error){process_hook_startup_abort();return (LONG)error;}
    return (LONG)process_hook_startup_commit();
}
