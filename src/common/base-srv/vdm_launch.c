#include <nt.h>
#include <basemsg.h>
#include <basevdm.h>
#include <wchar.h>
#include <stdlib.h>
#include "compat/base/base_client_interface.h"
#include "compat/include/guest_environment.h"
#include "common/protocol/command_environment_interface.h"
#include "launcher_interface.h"

BOOL BaseCreateVDMEnvironment(PWCHAR,ANSI_STRING *,UNICODE_STRING *);
BOOL BaseDestroyVDMEnvironment(ANSI_STRING *,UNICODE_STRING *);

/* The selected service may belong to another installation. */
static DWORD common_base_srv_guest_environment(HANDLE server,BOOL wow,ANSI_STRING *a,UNICODE_STRING *w)
{
    WCHAR path[MAX_PATH];
    DWORD n=ARRAYSIZE(path);
    if(!QueryFullProcessImageNameW(server,0,path,&n))return GetLastError();
    for(int i=0;i<2;i++){
        PWSTR last=wcsrchr(path,L'\\');
        if(!last)return ERROR_BAD_PATHNAME;
        *last=0;
    }
    PWSTR env=GetEnvironmentStringsW(),end=env;
    if(!env)return GetLastError();
    while(*end)end+=wcslen(end)+1;
    size_t extra=ARRAYSIZE(L"WIN16DIR=")+wcslen(path);
    PWSTR block=malloc(((size_t)(end-env)+extra+1)*sizeof(WCHAR)),out=block;
    DWORD error=ERROR_NOT_ENOUGH_MEMORY;
    if(block){
        for(PCWSTR p=env,next=env;p<end;p=next){
            next=p+wcslen(p)+1;
            if(!_wcsnicmp(p,L"WIN16DIR=",9) || common_protocol_command_binding_entry(p))continue;
            wmemcpy(out,p,(size_t)(next-p));
            out+=next-p;
        }
        swprintf_s(out,extra,L"WIN16DIR=%s",path);
        out[extra]=0;
        error=BaseCreateVDMEnvironment(block,a,w)?0:GetLastError();
        free(block);
    }
    FreeEnvironmentStringsW(env);
    if(error || !wow)return error;
    PSTR guest;
    error=compat_guest_fs_common_guest_environment_root(a->Buffer,a->Length,NULL,&guest,&n);
    if(!error){
        RtlFreeAnsiString(a);
        *a=(ANSI_STRING){(USHORT)n,(USHORT)(n+1),guest};
    }
    return error;
}

/* A parent completion can race InitTask. Recheck the latch before
 * consuming the parent's only result. Zero alone is not a startup. */
static DWORD common_base_srv_wow_ready(HANDLE server,HANDLE parent)
{
    HANDLE events[]={server,NULL,parent};
    BOOL started;
    DWORD error=common_base_srv_client_wow_startup(parent,&events[1],&started);
    if(error)return error;
    DWORD wake=started?WAIT_OBJECT_0+1:WaitForMultipleObjects(3,events,FALSE,INFINITE);
    if(wake==WAIT_FAILED)error=GetLastError();
    if(wake==WAIT_OBJECT_0)error=ERROR_INVALID_HANDLE;
    CloseHandle(events[1]);
    if(error)return common_base_srv_client_failure(error);
    if(wake==WAIT_OBJECT_0+1)return 0;
    error=common_base_srv_client_wow_startup(parent,&events[1],&started);
    if(error)return error;
    CloseHandle(events[1]);
    if(started)return 0;
    if(WaitForSingleObject(parent,0)!=WAIT_OBJECT_0)return ERROR_INVALID_STATE;
    DWORD code;
    if(!BaseCheckForVDM(parent,&code))return GetLastError();
    return code?code:ERROR_DLL_INIT_FAILED;
}

DWORD common_base_srv_launcher_vdm(common_base_srv_launch_scope *s,DWORD binary,PCWSTR app,PCWSTR cmd,PCWSTR directory,DWORD flags,BOOL wait)
{
    HANDLE server,parent=NULL,worker=NULL;
    DWORD error=common_base_srv_client_broker_process(&server);
    if(error)return error;
    BOOL wow=(binary&~BINARY_SUBTYPE_MASK)!=BINARY_TYPE_DOS;
    ANSI_STRING a={0};
    UNICODE_STRING w={0};
    error=common_base_srv_guest_environment(server,wow,&a,&w);
    if(!error){
        BASE_API_MSG message={0};
        ULONG task=0;
        STARTUPINFOW si={sizeof(si)};
        GetStartupInfoW(&si);
        si.dwFlags|=STARTF_USESTDHANDLES;
        si.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
        si.hStdOutput=GetStdHandle(STD_OUTPUT_HANDLE);
        si.hStdError=GetStdHandle(STD_ERROR_HANDLE);
        if(!BaseCheckVDM(binary,app,cmd,directory,&a,&message,&task,flags,s->nested || GetConsoleCP(),&si))
            error=GetLastError();
        else if(message.u.CheckVDM.VDMState==VDM_NOT_PRESENT)
            error=common_base_srv_client_start_vdm_worker(w.Buffer,w.Length/sizeof(WCHAR),
                si.dwFlags&STARTF_USESHOWWINDOW?si.wShowWindow:SW_SHOWDEFAULT,s->capability,&worker,&parent);
        else if(message.u.CheckVDM.VDMState!=VDM_PRESENT_AND_READY)error=ERROR_INVALID_DATA;
        else{
            parent=message.u.CheckVDM.WaitObjectForParent;
            if(!wow){
                error=s->capability?common_base_srv_client_request_frontend(s->capability):ERROR_INVALID_STATE;
                if(error==ERROR_ALREADY_EXISTS)error=0;
            }
        }
    }
    BaseDestroyVDMEnvironment(&a,&w);
    if(!error && wow)error=common_base_srv_wow_ready(server,parent);
    if(!error && (!wow || wait)){
        error=common_base_srv_launcher_wait(server,parent);
        if(!error && !BaseCheckForVDM(parent,&error))error=GetLastError();
    }
    CloseHandle(server);
    if(parent && parent!=worker)CloseHandle(parent);
    if(worker)CloseHandle(worker);
    return error;
}
