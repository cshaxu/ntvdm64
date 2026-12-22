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
/* The Win32 caller can supply a separate application. Only the other
 * form allows successive unquoted module prefixes. Never edit either field. */
static BOOL module_file(PCWSTR begin,size_t n,PWSTR work,PWSTR path)
{
    if(!n || n>=NTHOOK_COMMAND_CAPACITY)return FALSE;
    memcpy(work,begin,n*sizeof(WCHAR));
    work[n]=0;
    if(!win32_image_has_extension(work)) {
        if(n+4>=NTHOOK_COMMAND_CAPACITY)return FALSE;
        memcpy(work+n,L".exe",sizeof(L".exe"));
    }
    DWORD count=GetFullPathNameW(work,NTHOOK_COMMAND_CAPACITY,path,NULL);
    if(count && count<NTHOOK_COMMAND_CAPACITY) {
        DWORD a=GetFileAttributesW(path);
        if(a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_DIRECTORY))return TRUE;
    }
    if(wcspbrk(work,L"\\/:"))return FALSE;
    work[n]=0;
    count=SearchPathW(NULL,work,win32_image_has_extension(work) ? NULL : L".exe",NTHOOK_COMMAND_CAPACITY,path,NULL);
    if(!count || count>=NTHOOK_COMMAND_CAPACITY)return FALSE;
    DWORD a=GetFileAttributesW(path);
    return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_DIRECTORY);
}
static BOOL select_module(PCWSTR app,PCWSTR line,size_t length,PWSTR work,PWSTR path)
{
    if(app)return module_file(app,length,work,path);
    line+=wcsspn(line,L" \t");
    if(*line==L'"') {
        PCWSTR end=wcschr(++line,L'"');
        return end && module_file(line,end-line,work,path);
    }
    for(PCWSTR p=line;*p;++p) {
        p+=wcscspn(p,L" \t");
        if(module_file(line,p-line,work,path))return TRUE;
        if(!*p)break;
    }
    return FALSE;
}

/* BaseCheckVDM skips a matching full image or the first argument. */
static PCWSTR vdm_tail(PCWSTR path,PCWSTR line)
{
    if(!line)return L"";
    size_t n=wcslen(path);
    if(*line!=L'"' && n<wcslen(line) && !_wcsnicmp(path,line,n))line+=n;
    else {
        line+=wcsspn(line,L" \t");
        if(*line==L'"') {
            PCWSTR end=wcschr(line+1,L'"');
            if(!end)return L"";
            line=end+1;
        } else line+=wcscspn(line,L" \t");
    }
    return line+wcsspn(line,L" \t");
}

/* NULL output preserves the original native call. After a positive
 * classification, a failure to form the legacy command is terminal. */
static DWORD legacy_line(PCWSTR app,PCWSTR line,DWORD flags,PWSTR *out)
{
    if((!app && !line) || flags&(CREATE_NEW_CONSOLE|DETACHED_PROCESS|CREATE_NO_WINDOW))return 0;
    size_t n=wcsnlen_s(app ? app : line,NTHOOK_COMMAND_CAPACITY);
    if(!n || n==NTHOOK_COMMAND_CAPACITY)return 0;
    PWSTR path=HeapAlloc(GetProcessHeap(),0,(NTHOOK_COMMAND_CAPACITY+n+5)*sizeof(WCHAR));
    if(!path)return 0;
    DWORD type,error=0;
    if(select_module(app,line,n,path+NTHOOK_COMMAND_CAPACITY,path) &&
       !nthook_legacy_type_flags(path,flags,&type)) {
        PCWSTR launcher=nthook_process_context.launcher,tail=vdm_tail(path,line);
        size_t size=wcslen(launcher)+wcslen(path)+wcslen(tail)+7;
        if(size>32767)error=ERROR_FILENAME_EXCED_RANGE;
        else if(!(*out=HeapAlloc(GetProcessHeap(),0,size*sizeof(WCHAR))))error=ERROR_NOT_ENOUGH_MEMORY;
        else swprintf_s(*out,size,L"\"%ls\" \"%ls\" %ls",launcher,path,tail);
    }
    HeapFree(GetProcessHeap(),0,path);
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
    DWORD error=legacy_line(application,command,flags,&redirected);
    BOOL result=FALSE;
    if(!error) {
        result=create_w(redirected ? nthook_process_context.launcher : application,
            redirected ? redirected : command,process_attributes,thread_attributes,inherit,
            flags|CREATE_SUSPENDED,environment,directory,startup,process);
        result=finish(result,flags,process,redirected!=NULL);
        error=GetLastError();
    }
    if(redirected)HeapFree(GetProcessHeap(),0,redirected);
    --entering;SetLastError(error);return result;
}
static DWORD encode_ansi(PCWSTR source,PSTR dst,int bytes)
{
    BOOL lossy=FALSE;
    int count=WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,source,-1,dst,bytes,NULL,&lossy);
    return count && !lossy ? (DWORD)count : 0;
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
    /* Keep the caller's ANSI startup data, directory and environment intact. */
    LPCSTR fields[]={application,command};
    int sizes[2]={0};
    DWORD error=0;
    BOOL result=FALSE;
    WCHAR *wide=NULL,*redirected=NULL;
    char launcher[MAX_PATH*2],*encoded=NULL;
    for(unsigned i=0;i<2;i++)if(fields[i]) {
        sizes[i]=MultiByteToWideChar(CP_ACP,0,fields[i],-1,NULL,0);
        if(!sizes[i] || sizes[i]>32767){error=ERROR_INVALID_PARAMETER;goto done;}
    }
    if(application || command) {
        wide=HeapAlloc(GetProcessHeap(),0,(sizes[0]+sizes[1])*sizeof(*wide));
        if(!wide){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
        for(unsigned i=0;i<2;i++)if(fields[i] && !MultiByteToWideChar(CP_ACP,0,
            fields[i],-1,wide+(i ? sizes[0] : 0),sizes[i])){error=GetLastError();goto done;}
        error=legacy_line(application ? wide : NULL,command ? wide+sizes[0] : NULL,flags,&redirected);
        if(error)goto done;
    }
    if(redirected) {
        DWORD bytes=encode_ansi(redirected,NULL,0);
        if(!bytes || !encode_ansi(nthook_process_context.launcher,launcher,sizeof(launcher))) {
            error=ERROR_NO_UNICODE_TRANSLATION;goto done;
        }
        encoded=HeapAlloc(GetProcessHeap(),0,bytes);
        if(!encoded){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
        if(!encode_ansi(redirected,encoded,bytes)){error=ERROR_NO_UNICODE_TRANSLATION;goto done;}
    }
    result=create_a(encoded ? launcher : application,encoded ? encoded : command,
        process_attributes,thread_attributes,inherit,flags|CREATE_SUSPENDED,
        environment,directory,startup,process);
    result=finish(result,flags,process,encoded!=NULL);
    error=GetLastError();
done:
    if(encoded)HeapFree(GetProcessHeap(),0,encoded);
    if(redirected)HeapFree(GetProcessHeap(),0,redirected);
    if(wide)HeapFree(GetProcessHeap(),0,wide);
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
