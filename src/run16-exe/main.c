#include <nt.h>
#include <basevdm.h>
#include <vdmapi.h>
#include <stdio.h>
#include "admission.h"
#include "lib-win32/process-image/application_interface.h"
#include "common/base-srv/launcher_interface.h"
#include "common/base-srv/scope_interface.h"
#include "common/native-hook/context_interface.h"
#include "common/protocol/command_environment_interface.h"
#include "common/protocol/frontend_lifecycle_interface.h"
#include "compat/include/guest_fs.h"

/* Retry only the connection, never an admitted request. */
static DWORD run16_exe_connect_broker(void)
{
    ULONGLONG limit=GetTickCount64()+COMMON_PROTOCOL_LIFECYCLE_GRACE_MS;
    PROCESS_INFORMATION service={0};
    DWORD first=0,status;
    for(;;){
        ULONGLONG now=GetTickCount64();
        if(now>=limit){status=ERROR_TIMEOUT;break;}
        status=common_base_srv_connect_execution((DWORD)(limit-now));
        if(status!=RPC_S_SERVER_UNAVAILABLE && status!=ERROR_ACCESS_DENIED &&
           !(service.hProcess && status==RPC_S_NO_INTERFACES))break;
        if(!service.hProcess){
            first=status;
            WCHAR image[MAX_PATH],args[40];
            STARTUPINFOW start={sizeof(start)};
            status=compat_guest_fs_product_path_w(L"system32\\ntsrv.exe",image,ARRAYSIZE(image));
            if(!status)status=common_base_srv_broker_package_check_image(image);
            if(status)return status;
            swprintf_s(args,ARRAYSIZE(args),L"ntsrv.exe --id=%lu",common_base_srv_broker_run16_id);
            if(!CreateProcessW(image,args,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&start,&service))
                return GetLastError();
            CloseHandle(service.hThread);
        }
        now=GetTickCount64();
        if(now>=limit){status=ERROR_TIMEOUT;break;}
        DWORD event=WaitForSingleObject(service.hProcess,(DWORD)min(limit-now,50));
        if(event==WAIT_TIMEOUT)continue;
        if(event==WAIT_FAILED)status=GetLastError();
        else if(!GetExitCodeProcess(service.hProcess,&status) || !status)status=ERROR_PROCESS_ABORTED;
        else if(status==RPC_S_DUPLICATE_ENDPOINT)status=first;
        break;
    }
    if(service.hProcess)CloseHandle(service.hProcess);
    return status;
}

/* A physical directory may have multiple guest aliases. */
static PCWSTR run16_exe_command_directory(WCHAR *pair,DWORD capacity)
{
    DWORD length=GetEnvironmentVariableW(COMMON_PROTOCOL_CONSOLE_COMMAND_CWD_W,pair,capacity);
    if(!length)return NULL;
    SetEnvironmentVariableW(COMMON_PROTOCOL_CONSOLE_COMMAND_CWD_W,NULL);
    if(length>=capacity)return NULL;
    PWSTR host=wcschr(pair,L'|');
    if(!host)return NULL;
    *host++=0;
    if(!((pair[0]>=L'a' && pair[0]<=L'z') || (pair[0]>=L'A' && pair[0]<=L'Z')) ||
       pair[1]!=L':' || pair[2]!=L'\\')return NULL;
    WCHAR cwd[MAX_PATH];
    length=GetCurrentDirectoryW(ARRAYSIZE(cwd),cwd);
    return length && length<ARRAYSIZE(cwd) && !_wcsicmp(cwd,host) ? pair : NULL;
}
static BOOL run16_exe_owns_console(void)
{
    DWORD pid;
    return GetConsoleProcessList(&pid,1)==1 && pid==GetCurrentProcessId();
}
static DWORD run16_exe_detach_console(void)
{
    const DWORD streams[]={STD_INPUT_HANDLE,STD_OUTPUT_HANDLE,STD_ERROR_HANDLE};
    BOOL attached[3];
    DWORD mode;
    for(int i=0;i<3;i++)attached[i]=GetConsoleMode(GetStdHandle(streams[i]),&mode);
    if(!FreeConsole())return GetLastError();
    for(int i=0;i<3;i++)if(attached[i] && !SetStdHandle(streams[i],NULL))return GetLastError();
    return 0;
}

static DWORD run16_exe_launch(common_base_srv_launch_scope *s,run16_exe_launch_options opt,const common_native_hook_context *ctx,BOOL seeded,PCWSTR cwd)
{
    WCHAR path[MAX_PATH],normalized[MAX_PATH+MAXIMUM_VDM_COMMAND_LENGTH+8],shell[ARRAYSIZE(normalized)];
    BOOL own=run16_exe_owns_console(),batch=FALSE;
    DWORD native=0,binary=0,type,flags=ctx->creation_flags & COMMON_PROTOCOL_NATIVE_HOOK_FORCE_DOS;
    DWORD error=lib_win32_process_image_resolve_command(&opt.command,compat_guest_fs_image_suffixes,path,ARRAYSIZE(path),normalized,ARRAYSIZE(normalized));
    if(error)return error;
    if(*path && GetBinaryTypeW(path,&type)){
        if(flags && (type==SCS_WOW_BINARY || type==SCS_OS216_BINARY))type=SCS_DOS_BINARY;
        switch(type){
        case SCS_DOS_BINARY:binary=BINARY_TYPE_DOS;break;
        case SCS_PIF_BINARY:binary=BINARY_TYPE_DOS|BINARY_TYPE_DOS_PIF;break;
        case SCS_WOW_BINARY:binary=BINARY_TYPE_WIN16;break;
        case SCS_32BIT_BINARY:case SCS_64BIT_BINARY:break;
        default:return ERROR_NOT_SUPPORTED;
        }
    }else if(!*path || run16_exe_classify_native_launch_type(path,&native)){
        DWORD n=GetEnvironmentVariableW(L"COMSPEC",path,ARRAYSIZE(path));
        if(!n)return GetLastError();
        if(n>=ARRAYSIZE(path) || swprintf_s(shell,ARRAYSIZE(shell),L"\"%s\" /c %s",path,opt.command)<0)
            return ERROR_FILENAME_EXCED_RANGE;
        opt.command=shell;
        batch=TRUE;
    }
    if(!binary && !native)error=run16_exe_classify_native_launch_type(path,&native);
    BOOL wow=binary==BINARY_TYPE_WIN16;
    if(wow && own && run16_exe_owns_console())error=run16_exe_detach_console();
    BOOL text=binary ? !wow : batch || common_protocol_native_launch_type_is_text(native);
    if(!error)error=run16_exe_connect_broker();
    if(!error)error=common_base_srv_launcher_attach(s,seeded,ctx->frontend,ctx->execution,text,text && own);
    if(error)return error;
    if(!binary)return common_base_srv_launcher_native(s,path,opt.command,native,text || opt.wait);
    if(wow && (ctx->creation_flags & CREATE_SEPARATE_WOW_VDM)){
        binary=BINARY_TYPE_SEPWOW;
        flags|=CREATE_SEPARATE_WOW_VDM;
    }
    /* The directory boot loader replaces DOS memory and must own its worker. */
    PCWSTR leaf=wcsrchr(path,L'\\');
    BOOL boot=binary==BINARY_TYPE_DOS && !_wcsicmp(leaf?leaf+1:path,L"VDMBOOT.COM");
    if(!wow && (binary!=BINARY_TYPE_DOS || boot || (own && !s->nested)))flags|=CREATE_NEW_CONSOLE;
    return common_base_srv_launcher_vdm(s,binary,path,opt.command,s->nested && !wow ? cwd : NULL,flags,opt.wait);
}

/* Preserve the waiting launcher when its target handles a Console event. */
static BOOL WINAPI run16_exe_hold_wait(DWORD event)
{
    return event==CTRL_C_EVENT || event==CTRL_BREAK_EVENT;
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE previous,PWSTR command,int show)
{
    (void)instance;(void)previous;(void)show;
    run16_exe_launch_options opt;
    if(!run16_exe_parse_launch_options(command,&opt)){
        fputs("Usage: run16.exe [--id=N] [--wait] <binary> [arguments]\n",stderr);
        return ERROR_INVALID_PARAMETER;
    }
    WCHAR pair[2*MAX_PATH+2];
    PCWSTR cwd=run16_exe_command_directory(pair,ARRAYSIZE(pair));
    common_base_srv_launch_scope session={0};
    common_native_hook_context ctx={0};
    BOOL seeded=FALSE;
    DWORD result=common_native_hook_context_read(&ctx,&seeded);
    if(!result && seeded && ctx.mode!=COMMON_PROTOCOL_NATIVE_HOOK_LAUNCHER)result=ERROR_INVALID_DATA;
    if(!result){
        common_base_srv_broker_run16_id=seeded ? ctx.run16_id : opt.run16_id;
        result=SetConsoleCtrlHandler(run16_exe_hold_wait,TRUE) ? run16_exe_launch(&session,opt,&ctx,seeded,cwd) : GetLastError();
    }
    DWORD restored=common_base_srv_launcher_finish(&session);
    DWORD failure=common_base_srv_client_failure(0);
    common_base_srv_client_disconnect_current();
    if(seeded && ctx.frontend)CloseHandle(ctx.frontend);
    if(seeded && ctx.execution)CloseHandle(ctx.execution);
    return (int)(failure ? failure : result ? result : restored);
}
