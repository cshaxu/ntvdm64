#include "intercept.h"
#include "lib-win32/process-hook/startup_hooks_interface.h"
#include "lib-win32/process-hook/helper_interface.h"
#include "lib-win32/process-launch/child_interface.h"
#include "lib-win32/process-image/native_image_interface.h"
#include "common/base-srv/management_client_interface.h"
#include <wchar.h>
typedef BOOL (WINAPI *nthook_dll_create_process_a_fn)(LPCSTR,LPSTR,LPSECURITY_ATTRIBUTES,
    LPSECURITY_ATTRIBUTES,BOOL,DWORD,LPVOID,LPCSTR,LPSTARTUPINFOA,LPPROCESS_INFORMATION);
static lib_win32_process_hook_create_w nthook_dll_create_w;
static nthook_dll_create_process_a_fn nthook_dll_create_a;
static __declspec(thread) unsigned nthook_dll_entering;
typedef struct {
    PWSTR scratch,command;
    char launcher[MAX_PATH*2];
} nthook_dll_projection;
/* Observation failure must not turn a created child into a failed launch. */
static void nthook_dll_observe_created(HANDLE child,DWORD flags)
{
    common_rpc_management client={0};
    if(common_base_srv_management_open(&client))return;
    (void)common_rpc_observe_native_creation_bounded(&client,child,flags);
    common_base_srv_management_close(&client);
}
static BOOL nthook_dll_encode(PCWSTR input,PSTR output,int capacity)
{
    BOOL lossy=FALSE;
    return WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,input,-1,output,capacity,NULL,&lossy) && !lossy;
}
/* Only image-selection fields are converted. Native startup, environment,
 * directory and security parameters keep their original A/W semantics.
 * Scratch holds resolution, token copy and decoded inputs; after formatting,
 * the same storage can hold the ANSI redirected command. */
static DWORD nthook_dll_project(BOOL wide,const void *application,const void *command,DWORD flags,nthook_dll_projection *p)
{
    if(flags&(CREATE_NEW_CONSOLE|DETACHED_PROCESS|CREATE_NO_WINDOW))return 0;
    size_t a=wide ? 0 : strnlen_s(application,32766);
    size_t c=wide ? 0 : strnlen_s(command,32766);
    size_t n=wide ? wcsnlen_s(application ? application : command,NTHOOK_DLL_COMMAND_CAPACITY) : (application ? a : c);
    if(!n || n>=NTHOOK_DLL_COMMAND_CAPACITY)return 0;
    size_t chars=NTHOOK_DLL_COMMAND_CAPACITY+n+5+(wide ? 0 : a+c+2);
    p->scratch=LocalAlloc(LMEM_FIXED,chars*sizeof(WCHAR));
    if(!p->scratch)return wide ? 0 : ERROR_NOT_ENOUGH_MEMORY;
    PCWSTR app=application,line=command;
    if(!wide) {
        PWSTR decoded=p->scratch+NTHOOK_DLL_COMMAND_CAPACITY+n+5;
        if(application && !MultiByteToWideChar(CP_ACP,0,application,-1,decoded,(int)a+1))return ERROR_INVALID_PARAMETER;
        if(command && !MultiByteToWideChar(CP_ACP,0,command,-1,decoded+a+1,(int)c+1))return ERROR_INVALID_PARAMETER;
        app=application ? decoded : NULL;line=command ? decoded+a+1 : NULL;
    }
    PCWSTR tail=nthook_dll_image_tail(app,line,p->scratch),launcher=nthook_dll_process_context.launcher;
    if(!tail || !nthook_dll_legacy_image(p->scratch,flags))return 0;
    chars=wcslen(launcher)+wcslen(p->scratch)+wcslen(tail)+7;
    if(chars>32767)return ERROR_FILENAME_EXCED_RANGE;
    p->command=LocalAlloc(LMEM_FIXED,chars*sizeof(WCHAR));
    if(!p->command)return ERROR_NOT_ENOUGH_MEMORY;
    swprintf_s(p->command,chars,L"\"%ls\" \"%ls\" %ls",launcher,p->scratch,tail);
    if(!wide && (!nthook_dll_encode(launcher,p->launcher,sizeof(p->launcher)) ||
        !nthook_dll_encode(p->command,(PSTR)p->scratch,NTHOOK_DLL_COMMAND_CAPACITY*sizeof(WCHAR))))
        return ERROR_NO_UNICODE_TRANSLATION;
    return 0;
}
/* Only a new, unreturned child belongs to this transaction. */
static BOOL nthook_dll_complete(nthook_dll_projection *p,BOOL created,DWORD error,DWORD flags,PROCESS_INFORMATION *child)
{
    BOOL redirected=p->command!=NULL;
    LocalFree(p->command);LocalFree(p->scratch);
    if(created) {
        DWORD saved=error,machine,subsystem=0;
        BOOL launcher=FALSE;
        common_native_hook_context context=nthook_dll_process_context;
        context.creation_flags=redirected ? flags&COMMON_PROTOCOL_NATIVE_HOOK_CREATION_FLAGS : 0;
        error=common_native_hook_launcher_target(child->hProcess,&context,&launcher);
        launcher=launcher || redirected;
        if(!launcher && (lib_win32_process_image_native_process_image(child->hProcess,&machine,&subsystem) ||
            subsystem!=IMAGE_SUBSYSTEM_WINDOWS_CUI ||
            flags&(CREATE_NEW_CONSOLE|DETACHED_PROCESS|CREATE_NO_WINDOW)))
            context.frontend=context.execution=NULL;
        if(!error)error=common_native_hook_install(child->hProcess,&context,
            launcher ? COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER : COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT);
        if(!error)nthook_dll_observe_created(child->hProcess,flags);
        error=lib_win32_process_launch_commit(child,error,!(flags&CREATE_SUSPENDED));
        created=!error;
        if(created)error=saved;
    }
    --nthook_dll_entering;SetLastError(error);return created;
}
static BOOL WINAPI nthook_dll_hooked_w(LPCWSTR application,LPWSTR command,
    LPSECURITY_ATTRIBUTES pa,LPSECURITY_ATTRIBUTES ta,BOOL inherit,DWORD flags,
    LPVOID environment,LPCWSTR directory,LPSTARTUPINFOW startup,LPPROCESS_INFORMATION process)
{
    if(nthook_dll_entering || !process || !startup || flags&(DEBUG_PROCESS|DEBUG_ONLY_THIS_PROCESS))
        return nthook_dll_create_w(application,command,pa,ta,inherit,flags,environment,directory,startup,process);
    ++nthook_dll_entering;
    nthook_dll_projection p={0};BOOL created=FALSE;
    DWORD error=nthook_dll_project(TRUE,application,command,flags,&p);
    LocalFree(p.scratch);p.scratch=NULL;
    if(!error) {
        created=nthook_dll_create_w(p.command ? nthook_dll_process_context.launcher : application,
            p.command ? p.command : command,pa,ta,inherit,flags|CREATE_SUSPENDED,environment,directory,startup,process);
        error=GetLastError();
    }
    return nthook_dll_complete(&p,created,error,flags,process);
}
static BOOL WINAPI nthook_dll_hooked_a(LPCSTR application,LPSTR command,
    LPSECURITY_ATTRIBUTES pa,LPSECURITY_ATTRIBUTES ta,BOOL inherit,DWORD flags,
    LPVOID environment,LPCSTR directory,LPSTARTUPINFOA startup,LPPROCESS_INFORMATION process)
{
    if(nthook_dll_entering || !process || !startup || flags&(DEBUG_PROCESS|DEBUG_ONLY_THIS_PROCESS))
        return nthook_dll_create_a(application,command,pa,ta,inherit,flags,environment,directory,startup,process);
    ++nthook_dll_entering;
    nthook_dll_projection p={0};BOOL created=FALSE;
    DWORD error=nthook_dll_project(FALSE,application,command,flags,&p);
    if(!error) {
        created=nthook_dll_create_a(p.command ? p.launcher : application,p.command ? (PSTR)p.scratch : command,
            pa,ta,inherit,flags|CREATE_SUSPENDED,environment,directory,startup,process);
        error=GetLastError();
    }
    return nthook_dll_complete(&p,created,error,flags,process);
}
LONG nthook_dll_attach(void)
{
    nthook_dll_create_w=CreateProcessW;nthook_dll_create_a=CreateProcessA;
    DWORD error=lib_win32_process_hook_startup_begin();
    if(!error)error=lib_win32_process_hook_startup_attach(&nthook_dll_create_w,(void *)nthook_dll_hooked_w);
    if(!error)error=lib_win32_process_hook_startup_attach(&nthook_dll_create_a,(void *)nthook_dll_hooked_a);
    if(error){lib_win32_process_hook_startup_abort();return (LONG)error;}
    return (LONG)lib_win32_process_hook_startup_commit();
}
