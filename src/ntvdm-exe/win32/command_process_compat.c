#include "ntvdm-exe/command/command_launch.h"
#include "compat/command/command_process_interface.h"
#include "compat/command/command_services_interface.h"
#include "compat/command/mvdm_command_launch_request_interface.h"
#include "compat/include/system_root.h"
#include "common/protocol/command_environment_interface.h"
#include "console_client.h"
#include "vdmapi.h"
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include "common/base-srv/scope_interface.h"
#include "compat/command/mvdm_command_native_child_interface.h"
#include "lib-win32/process-launch/attributes_interface.h"
#include "lib-win32/process-launch/child_interface.h"
#include "common/native-hook/installer_interface.h"
static BOOL ntvdm_exe_create_policy_child(LPCSTR application,LPSTR command,
    LPSECURITY_ATTRIBUTES process_attributes,LPSECURITY_ATTRIBUTES thread_attributes,
    BOOL inherit,DWORD flags,LPVOID environment,LPCSTR directory,
    LPSTARTUPINFOA startup,LPPROCESS_INFORMATION process,HANDLE frontend,HANDLE execution,
    BOOL explicit_handles)
{
    common_native_hook_context context;
    lib_win32_process_launch_attributes attributes={0};
    STARTUPINFOEXA extended={0};
    HANDLE handles[5];
    BOOL created;
    DWORD error=common_native_hook_context_paths(&context);
    if(error){SetLastError(error);return FALSE;}
    context.run16_id=common_base_srv_broker_run16_id;
    context.frontend=frontend;context.execution=execution;
    if(explicit_handles){
        handles[0]=frontend;handles[1]=execution;
        handles[2]=startup->hStdInput;handles[3]=startup->hStdOutput;handles[4]=startup->hStdError;
        error=lib_win32_process_launch_attributes_init(&attributes,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
            handles,sizeof(handles));
        if(error){lib_win32_process_launch_attributes_destroy(&attributes);SetLastError(error);return FALSE;}
        extended.StartupInfo=*startup;extended.StartupInfo.cb=sizeof(extended);
        extended.lpAttributeList=attributes.list;
        startup=&extended.StartupInfo;flags|=EXTENDED_STARTUPINFO_PRESENT;
    }
    created=CreateProcessA(application,command,process_attributes,thread_attributes,
        inherit,flags|CREATE_SUSPENDED,environment,directory,startup,process);
    error=GetLastError();
    lib_win32_process_launch_attributes_destroy(&attributes);
    if(!created){SetLastError(error);return FALSE;}
    /* The installer recognizes the pinned Run16 image and gives it a copied
     * launcher payload only. Native images receive their matching-width Hook.
     * Neither the user command tail nor its environment carries this policy. */
    error=common_native_hook_install(process->hProcess,&context,COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT);
    return lib_win32_process_launch_commit(process,error,!(flags&CREATE_SUSPENDED))==ERROR_SUCCESS;
}

static size_t ntvdm_exe_entry_size(const BYTE *s,BOOL wide)
{
    return wide ? (wcslen((const WCHAR *)s)+1)*sizeof(WCHAR) : strlen((const char *)s)+1;
}

/* Filter stale launcher entries without changing any guest or parent strings. */
static DWORD ntvdm_exe_child_block(const compat_command_child_request *r,HANDLE caps[2],DWORD mask,void **out)
{
    static const char *keys[]={COMMON_PROTOCOL_COMMAND_FRONTEND "=",COMMON_PROTOCOL_COMMAND_EXECUTION "=",
        COMMON_PROTOCOL_CONSOLE_COMMAND_STREAMS_ENTRY,COMMON_PROTOCOL_CONSOLE_COMMAND_CWD "="};
    BOOL wide=(r->flags&CREATE_UNICODE_ENVIRONMENT)!=0;
    size_t unit=wide ? sizeof(WCHAR) : 1;
    if(r->guest_directory && (wide || !r->directory))return ERROR_INVALID_PARAMETER;
    const BYTE *env=r->environment;
    if(!env)env=wide ? (BYTE *)GetEnvironmentStringsW() : (BYTE *)GetEnvironmentStringsA();
    if(!env)return GetLastError();
    size_t size=0;
    while(ntvdm_exe_entry_size(env+size,wide)>unit)size+=ntvdm_exe_entry_size(env+size,wide);
    size_t extra=r->guest_directory ? strlen(keys[3])+strlen(r->guest_directory)+strlen(r->directory)+2 : 0;
    char fields[192];
    int count=sprintf_s(fields,sizeof(fields),"%s%lx%c%s%lx%c%s%lu",keys[0],(ULONG)(ULONG_PTR)caps[0],0,
        keys[1],(ULONG)(ULONG_PTR)caps[1],0,keys[2],mask);
    BYTE *dst=*out=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,size+extra+(count+2)*unit);
    if(dst){
        for(const BYTE *p=env;p<env+size;){
            BOOL skip;
            if(wide)skip=common_protocol_command_binding_entry((PCWSTR)p) ||
                !_wcsnicmp((PCWSTR)p,COMMON_PROTOCOL_CONSOLE_COMMAND_CWD_W L"=",sizeof(COMMON_PROTOCOL_CONSOLE_COMMAND_CWD));
            else {
                unsigned i=0;
                while(i<ARRAYSIZE(keys) && _strnicmp((PCSTR)p,keys[i],strlen(keys[i])))++i;
                skip=i<ARRAYSIZE(keys);
            }
            size_t n=ntvdm_exe_entry_size(p,wide);
            if(!skip){memcpy(dst,p,n);dst+=n;}
            p+=n;
        }
        for(int i=0;i<=count;i++,dst+=unit)*dst=(BYTE)fields[i];
        if(extra)sprintf_s((char *)dst,extra,"%s%s|%s",keys[3],r->guest_directory,r->directory);
    }
    if(!r->environment){
        if(wide)FreeEnvironmentStringsW((WCHAR *)env);
        else FreeEnvironmentStringsA((char *)env);
    }
    return dst ? 0 : ERROR_NOT_ENOUGH_MEMORY;
}

static DWORD ntvdm_exe_launch(compat_command_child_request *r,ntvdm_exe_session *owner,HANDLE *context)
{
    char path[MAX_PATH],line[MAX_PATH*2+MAXIMUM_VDM_COMMAND_LENGTH+16];
    LPSTR command=r->command;
    if(!r->application && command && *command){
        DWORD error=compat_guest_fs_product_path_a(L"system32\\run16.exe",path,sizeof(path));
        if(error)return error;
        const char *tail=r->service==COMPAT_COMMAND_SERVICE_EXECUTE && r->service_tail ? r->service_tail : command;
        int n=snprintf(line,sizeof(line),r->service==COMPAT_COMMAND_SERVICE_INTERACTIVE ?
            "\"%s\" \"%s\"" : "\"%s\" %s",path,tail);
        if(n<0 || (size_t)n>=sizeof(line))return ERROR_FILENAME_EXCED_RANGE;
        command=line;
    }
    HANDLE self=GetCurrentProcess(),owned[5]={0},streams[3];
    DWORD error=0,mask=0,flags=r->flags;
    STARTUPINFOA si=*r->startup;
    void *block=NULL;
    if(context){
        for(unsigned i=0;i<2 && !error;++i)
            if(!DuplicateHandle(self,context[i],self,&owned[i],SYNCHRONIZE,TRUE,0))error=GetLastError();
    }else if(!ntvdm_exe_console_inherit_launch_capabilities(owner,owned,owned+1))return GetLastError();
    if(!error && owned[0]){
        if(!r->inherit)error=ERROR_INVALID_PARAMETER;
        for(unsigned i=0;i<3 && !error;i++){
            DWORD kind=r->stream_kinds[i];
            if(kind && kind!=(i ? 2u : 1u)){error=ERROR_INVALID_HANDLE;break;}
            streams[i]=r->streams[i];
            if(kind)mask|=1u<<i;
            if(!kind && !context)continue;
            if(!DuplicateHandle(self,streams[i],self,&owned[i+2],SYNCHRONIZE,TRUE,kind ? 0 : DUPLICATE_SAME_ACCESS))
                error=GetLastError();
            streams[i]=owned[i+2];
        }
        if(!error){
            si.dwFlags|=STARTF_USESTDHANDLES;
            si.hStdInput=streams[0];si.hStdOutput=streams[1];si.hStdError=streams[2];
            if(!(flags&(CREATE_NEW_CONSOLE|CREATE_NO_WINDOW)))flags|=DETACHED_PROCESS;
            error=ntvdm_exe_child_block(r,owned,mask,&block);
        }
    }
    if(!error && !ntvdm_exe_create_policy_child(r->application,command,r->process_attributes,r->thread_attributes,
        r->inherit,flags,block ? block : r->environment,r->directory,&si,r->process,owned[0],owned[1],context!=NULL))
        error=GetLastError();
    if(block)HeapFree(GetProcessHeap(),0,block);
    for(unsigned i=0;i<ARRAYSIZE(owned);i++)if(owned[i])CloseHandle(owned[i]);
    return error;
}

void ntvdm_exe_command_start_original(void *context,compat_command_child_request *r)
{
    ntvdm_exe_session *s=context;
    r->error=r->host && (!s || &s->host_context!=r->host) ? ERROR_INVALID_STATE : ntvdm_exe_launch(r,r->host ? s : NULL,NULL);
    r->created=!r->error;
}

DWORD ntvdm_exe_command_launch_start(compat_command_launch *job,HANDLE frontend,HANDLE execution,
    DWORD flags,PROCESS_INFORMATION *pi)
{
    if(pi)*pi=(PROCESS_INFORMATION){0};
    if(!job || !pi || !frontend || frontend==INVALID_HANDLE_VALUE || !execution || execution==INVALID_HANDLE_VALUE ||
       (flags&~(CREATE_SUSPENDED|CREATE_DEFAULT_ERROR_MODE)))return ERROR_INVALID_PARAMETER;
    if(InterlockedExchange(&job->started,1))return ERROR_INVALID_STATE;
    STARTUPINFOA si={sizeof(si)};
    HANDLE context[]={frontend,execution};
    compat_command_child_request request={.command=job->command,.service=job->service,.inherit=TRUE,
        .flags=flags,.environment=job->environment,.directory=job->directory,.startup=&si,.process=pi};
    for(unsigned i=0;i<3;i++){
        request.streams[i]=job->streams[i];
        if(job->console_mask&(1u<<i))request.stream_kinds[i]=i ? 2 : 1;
    }
    return ntvdm_exe_launch(&request,NULL,context);
}
