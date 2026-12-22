#include <nt.h>
#include <basevdm.h>
#include <vdmapi.h>
#include <stdio.h>
#include "admission.h"
#include "lib-win32/process-image/application.h"
#include "common/base_srv/launcher.h"
#include "common/base_srv/scope.h"
#include "common/native-hook/context.h"
#include "common/protocol/command_environment.h"
#include "common/protocol/frontend_lifecycle.h"
#include "compat/include/system_root.h"

/* Retry only the connection, never an admitted request. */
static DWORD connect_broker(void)
{
    ULONGLONG limit=GetTickCount64()+OPENNT_LIFECYCLE_GRACE_MS;
    PROCESS_INFORMATION service={0};
    DWORD first=0,status;
    for(;;){
        ULONGLONG now=GetTickCount64();
        if(now>=limit){status=ERROR_TIMEOUT;break;}
        status=NtvdmBaseConnectExecution((DWORD)(limit-now));
        if(status!=RPC_S_SERVER_UNAVAILABLE && status!=ERROR_ACCESS_DENIED &&
           !(service.hProcess && status==RPC_S_NO_INTERFACES))break;
        if(!service.hProcess){
            first=status;
            WCHAR image[MAX_PATH],args[40];
            STARTUPINFOW start={sizeof(start)};
            status=compat_product_path_w(L"system32\\ntsrv.exe",image,ARRAYSIZE(image));
            if(!status)status=broker_package_check_image(image);
            if(status)return status;
            swprintf_s(args,ARRAYSIZE(args),L"ntsrv.exe --id=%lu",broker_run16_id);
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
static PCWSTR command_directory(WCHAR *pair,DWORD capacity)
{
    DWORD length=GetEnvironmentVariableW(CONSOLE_COMMAND_CWD_W,pair,capacity);
    if(!length)return NULL;
    SetEnvironmentVariableW(CONSOLE_COMMAND_CWD_W,NULL);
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
static BOOL owns_console(void)
{
    DWORD pid;
    return GetConsoleProcessList(&pid,1)==1 && pid==GetCurrentProcessId();
}
static DWORD detach_console(void)
{
    const DWORD streams[]={STD_INPUT_HANDLE,STD_OUTPUT_HANDLE,STD_ERROR_HANDLE};
    BOOL attached[3];
    DWORD mode;
    for(int i=0;i<3;i++)attached[i]=GetConsoleMode(GetStdHandle(streams[i]),&mode);
    if(!FreeConsole())return GetLastError();
    for(int i=0;i<3;i++)if(attached[i] && !SetStdHandle(streams[i],NULL))return GetLastError();
    return 0;
}

static DWORD launch(LaunchScope *s,run16_launch_options opt,const nthook_context *ctx,BOOL seeded,PCWSTR cwd)
{
    static PCWSTR const suffix[]={L".com",L".exe",L".bat",L".pif",NULL};
    WCHAR path[MAX_PATH],normalized[MAX_PATH+MAXIMUM_VDM_COMMAND_LENGTH+8],shell[ARRAYSIZE(normalized)];
    BOOL own=owns_console(),batch=FALSE;
    DWORD native=0,binary=0,type,flags=ctx->creation_flags & NATIVE_HOOK_FORCE_DOS;
    DWORD error=win32_resolve_command(&opt.command,suffix,path,ARRAYSIZE(path),normalized,ARRAYSIZE(normalized));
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
    }else if(!*path || run16_classify_native_launch_type(path,&native)){
        DWORD n=GetEnvironmentVariableW(L"COMSPEC",path,ARRAYSIZE(path));
        if(!n)return GetLastError();
        if(n>=ARRAYSIZE(path) || swprintf_s(shell,ARRAYSIZE(shell),L"\"%s\" /c %s",path,opt.command)<0)
            return ERROR_FILENAME_EXCED_RANGE;
        opt.command=shell;
        batch=TRUE;
    }
    if(!binary && !native)error=run16_classify_native_launch_type(path,&native);
    BOOL wow=binary==BINARY_TYPE_WIN16;
    if(wow && own && owns_console())error=detach_console();
    BOOL text=binary ? !wow : batch || OpenNtBaseNativeLaunchTypeIsText(native);
    if(!error)error=connect_broker();
    if(!error)error=launcher_attach(s,seeded,ctx->frontend,ctx->execution,text,text && own);
    if(error)return error;
    if(!binary)return launcher_native(s,path,opt.command,native,text || opt.wait);
    if(wow && (ctx->creation_flags & CREATE_SEPARATE_WOW_VDM)){
        binary=BINARY_TYPE_SEPWOW;
        flags|=CREATE_SEPARATE_WOW_VDM;
    }
    if(!wow && (binary!=BINARY_TYPE_DOS || (own && !s->nested)))flags|=CREATE_NEW_CONSOLE;
    return launcher_vdm(s,binary,path,opt.command,s->nested && !wow ? cwd : NULL,flags,opt.wait);
}

/* Preserve the waiting launcher when its target handles a Console event. */
static BOOL WINAPI hold_wait(DWORD event)
{
    return event==CTRL_C_EVENT || event==CTRL_BREAK_EVENT;
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE previous,PWSTR command,int show)
{
    (void)instance;(void)previous;(void)show;
    run16_launch_options opt;
    if(!run16_parse_launch_options(command,&opt)){
        fputs("Usage: run16.exe [--id=N] [--wait] <binary> [arguments]\n",stderr);
        return ERROR_INVALID_PARAMETER;
    }
    WCHAR pair[2*MAX_PATH+2];
    PCWSTR cwd=command_directory(pair,ARRAYSIZE(pair));
    LaunchScope session={0};
    nthook_context ctx={0};
    BOOL seeded=FALSE;
    DWORD result=nthook_context_read(&ctx,&seeded);
    if(!result && seeded && ctx.mode!=NATIVE_HOOK_LAUNCHER)result=ERROR_INVALID_DATA;
    if(!result){
        broker_run16_id=seeded ? ctx.run16_id : opt.run16_id;
        result=SetConsoleCtrlHandler(hold_wait,TRUE) ? launch(&session,opt,&ctx,seeded,cwd) : GetLastError();
    }
    DWORD restored=launcher_finish(&session);
    DWORD failure=OpenNtBaseClientFailure(0);
    OpenNtBaseClientDisconnectCurrent();
    if(seeded && ctx.frontend)CloseHandle(ctx.frontend);
    if(seeded && ctx.execution)CloseHandle(ctx.execution);
    return (int)(failure ? failure : result ? result : restored);
}
