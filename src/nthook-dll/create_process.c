#include "lib-win32/process-image/application_search.h"
#include "intercept.h"
#include "lib-win32/process-hook/startup_hooks.h"
#include "lib-win32/process-hook/helper.h"
#include "lib-win32/rpc/local_binding.h"
#include "common/rpc/management.h"
#include "common/base_srv/scope.h"
#include <wchar.h>
typedef BOOL (WINAPI *create_process_a_fn)(LPCSTR,LPSTR,LPSECURITY_ATTRIBUTES,
    LPSECURITY_ATTRIBUTES,BOOL,DWORD,LPVOID,LPCSTR,LPSTARTUPINFOA,LPPROCESS_INFORMATION);
static process_hook_create_w create_w;
static create_process_a_fn create_a;
static __declspec(thread) unsigned entering;
#define NTHOOK_COMMAND_CAPACITY 32768u
/* Called only from the successful creation transaction, never DllMain.
 * Stateless finite publication: a missing/slow broker is diagnostic loss,
 * not a failed launch. No registration, retry, helper or inherited token. */
static void observe_created(HANDLE child,DWORD flags)
{
    broker_rpc_scope scope={0};common_rpc_management client={0};
    uint64_t identity=0;
    DWORD saved=GetLastError();
    if(!broker_rpc_capture_scope(&scope))goto done;
    if(common_rpc_bind_local(scope.endpoint,&client.binding)!=RPC_S_OK)goto done;
    client.process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,GetCurrentProcessId());
    if(client.process)(void)common_rpc_observe_native_creation_bounded(&client,child,flags,&identity);
done:
    if(client.process)CloseHandle(client.process);
    if(client.binding)RpcBindingFree(&client.binding);
    SetLastError(saved);
}
/* Only a newly created, unreturned child belongs to this rollback. */
static BOOL finish(BOOL created,DWORD flags,PROCESS_INFORMATION *child,BOOL launcher)
{
    if(!created)return FALSE;
    DWORD saved=GetLastError(),error=ERROR_SUCCESS;
    nthook_context context=nthook_process_context;
    /* One redirected request, not a persistent descendant policy. */
    context.creation_flags=launcher ? flags & NATIVE_HOOK_CREATION_FLAGS : 0;
    {
        BOOL actual_launcher=FALSE;
        error=nthook_launcher_target(child->hProcess,&context,&actual_launcher);
        launcher=launcher || actual_launcher;
        DWORD subsystem=0;
        if(!launcher && (nthook_native_subsystem(child->hProcess,&subsystem) ||
            subsystem!=IMAGE_SUBSYSTEM_WINDOWS_CUI ||
            flags&(CREATE_NEW_CONSOLE|DETACHED_PROCESS|CREATE_NO_WINDOW)))
            context.frontend=context.execution=NULL;
        if(!error)error=nthook_install(child->hProcess,&context,
            launcher ? NATIVE_HOOK_LAUNCHER : NATIVE_HOOK_INTERCEPT);
    }
    if(!error)observe_created(child->hProcess,flags);
    if(!error && !(flags&CREATE_SUSPENDED) && ResumeThread(child->hThread)==(DWORD)-1)
        error=GetLastError();
    if(error) {
        (void)nthook_abort_child(child,error);
        return FALSE;
    }
    SetLastError(saved);return TRUE;
}
static BOOL is_file(PCWSTR path,DWORD length)
{
    if(!length || length>=NTHOOK_COMMAND_CAPACITY)return FALSE;
    DWORD attrs=GetFileAttributesW(path);
    return attrs!=INVALID_FILE_ATTRIBUTES && !(attrs&FILE_ATTRIBUTE_DIRECTORY);
}

/* Explicit application wins. Otherwise try each unquoted prefix in order.
 * Stop at the first existing file even if it turns out to be native. */
static BOOL resolve_image(PCWSTR app,PCWSTR line,PWSTR name,PWSTR path)
{
    PCWSTR start=app ? app : line+wcsspn(line,L" \t");
    BOOL quoted=!app && *start==L'"';
    if(quoted)++start;
    PCWSTR end=app ? start+wcslen(start) : quoted ? wcschr(start,L'"') : start+wcscspn(start,L" \t");
    while(end && end>start) {
        size_t length=end-start;
        memcpy(name,start,length*sizeof(*name));
        name[length]=0;
        if(!win32_image_has_extension(name))
            memcpy(name+length,L".exe",sizeof(L".exe"));
        DWORD n=GetFullPathNameW(name,NTHOOK_COMMAND_CAPACITY,path,NULL);
        if(is_file(path,n))return TRUE;
        if(!wcspbrk(name,L"\\/:") && is_file(path,
            SearchPathW(NULL,name,NULL,NTHOOK_COMMAND_CAPACITY,path,NULL)))return TRUE;
        if(app || quoted || !*end)break;
        ++end;
        end+=wcscspn(end,L" \t");
    }
    return FALSE;
}

static PCWSTR arguments(PCWSTR path,PCWSTR line)
{
    if(!line)return L"";
    size_t n=wcslen(path);
    if(*line!=L'"' && !_wcsnicmp(path,line,n))line+=n;
    else {
        line+=wcsspn(line,L" \t");
        if(*line==L'"') {
            line=wcschr(line+1,L'"');
            if(!line)return L"";
            ++line;
        } else line+=wcscspn(line,L" \t");
    }
    return line+wcsspn(line,L" \t");
}

static BOOL encode_ansi(PCWSTR source,PSTR dst,int bytes)
{
    BOOL lossy=FALSE;
    int count=WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,source,-1,dst,bytes,NULL,&lossy);
    return count && !lossy;
}
/* The resolved path is dead after formatting. Reuse it as the ANSI
 * command buffer. Only the two selection fields ever change encoding. */
static DWORD project(PCWSTR app,PCWSTR line,DWORD flags,PWSTR *out,PSTR *ansi,LPSTR launcher)
{
    if(flags&(CREATE_NEW_CONSOLE|DETACHED_PROCESS|CREATE_NO_WINDOW))return 0;
    size_t n=wcsnlen_s(app ? app : line,NTHOOK_COMMAND_CAPACITY);
    if(!n || n==NTHOOK_COMMAND_CAPACITY)return 0;
    PWSTR path=LocalAlloc(LMEM_FIXED,(NTHOOK_COMMAND_CAPACITY+n+5)*sizeof(WCHAR));
    if(!path)return 0;
    DWORD type,error=0;
    if(resolve_image(app,line,path+NTHOOK_COMMAND_CAPACITY,path) &&
       !nthook_legacy_type_flags(path,flags,&type)) {
        PCWSTR exe=nthook_process_context.launcher,tail=arguments(path,line);
        size_t chars=wcslen(exe)+wcslen(path)+wcslen(tail)+7;
        if(chars>32767)error=ERROR_FILENAME_EXCED_RANGE;
        else if(!(*out=LocalAlloc(LMEM_FIXED,chars*sizeof(WCHAR))))error=ERROR_NOT_ENOUGH_MEMORY;
        else swprintf_s(*out,chars,L"\"%ls\" \"%ls\" %ls",exe,path,tail);
        if(!error && ansi) {
            if(!encode_ansi(exe,launcher,MAX_PATH*2) ||
               !encode_ansi(*out,(PSTR)path,NTHOOK_COMMAND_CAPACITY*sizeof(WCHAR)))
                error=ERROR_NO_UNICODE_TRANSLATION;
            else {*ansi=(PSTR)path;return 0;}
        }
    }
    LocalFree(path);
    return error;
}
static BOOL WINAPI hooked_w(LPCWSTR application,LPWSTR command,
    LPSECURITY_ATTRIBUTES process_attributes,LPSECURITY_ATTRIBUTES thread_attributes,
    BOOL inherit,DWORD flags,LPVOID environment,LPCWSTR directory,
    LPSTARTUPINFOW startup,LPPROCESS_INFORMATION process)
{
    if(entering || !process || !startup || flags&(DEBUG_PROCESS|DEBUG_ONLY_THIS_PROCESS))
        return create_w(application,command,process_attributes,thread_attributes,
            inherit,flags,environment,directory,startup,process);
    ++entering;
    PWSTR redirected=NULL;
    DWORD error=project(application,command,flags,&redirected,NULL,NULL);
    BOOL result=FALSE;
    if(!error) {
        result=create_w(redirected ? nthook_process_context.launcher : application,
            redirected ? redirected : command,process_attributes,thread_attributes,inherit,
            flags|CREATE_SUSPENDED,environment,directory,startup,process);
        result=finish(result,flags,process,redirected!=NULL);
        error=GetLastError();
    }
    LocalFree(redirected);
    --entering;SetLastError(error);return result;
}
static BOOL WINAPI hooked_a(LPCSTR application,LPSTR command,
    LPSECURITY_ATTRIBUTES process_attributes,LPSECURITY_ATTRIBUTES thread_attributes,
    BOOL inherit,DWORD flags,LPVOID environment,LPCSTR directory,
    LPSTARTUPINFOA startup,LPPROCESS_INFORMATION process)
{
    if(entering || !process || !startup || flags&(DEBUG_PROCESS|DEBUG_ONLY_THIS_PROCESS))
        return create_a(application,command,process_attributes,thread_attributes,
            inherit,flags,environment,directory,startup,process);
    ++entering;
    /* Only project the two image-selection fields. Leave STARTUPINFOA,
     * directory, handles and any caller-supplied environment untouched. */
    BOOL result=FALSE;
    DWORD error=ERROR_INVALID_PARAMETER;
    PWSTR wide=NULL,redirected=NULL;
    char launcher[MAX_PATH*2],*encoded=NULL;
    if(application || command) {
        int a=(int)strnlen_s(application,32766)+1;
        int c=(int)strnlen_s(command,32766)+1;
        wide=LocalAlloc(LMEM_FIXED,(a+c)*sizeof(WCHAR));
        if(!wide){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
        if(application && !MultiByteToWideChar(CP_ACP,0,application,-1,wide,a))goto done;
        if(command && !MultiByteToWideChar(CP_ACP,0,command,-1,wide+a,c))goto done;
        error=project(application ? wide : NULL,command ? wide+a : NULL,flags,
            &redirected,&encoded,launcher);
        if(error)goto done;
    }
    result=create_a(encoded ? launcher : application,encoded ? encoded : command,
        process_attributes,thread_attributes,inherit,flags|CREATE_SUSPENDED,
        environment,directory,startup,process);
    result=finish(result,flags,process,encoded!=NULL);
    error=GetLastError();
done:
    LocalFree(encoded);
    LocalFree(redirected);
    LocalFree(wide);
    --entering;SetLastError(error);return result;
}
LONG nthook_attach(void)
{
    DWORD error;
    /* Resolve dllimport pointers at runtime: a C static initializer may use
     * an image-local import thunk instead of the shared system entry. */
    create_w=CreateProcessW;create_a=CreateProcessA;
    error=process_hook_startup_begin();
    if(!error)error=process_hook_startup_attach(&create_w,(void *)hooked_w);
    if(!error)error=process_hook_startup_attach(&create_a,(void *)hooked_a);
    if(error){process_hook_startup_abort();return (LONG)error;}
    return (LONG)process_hook_startup_commit();
}
