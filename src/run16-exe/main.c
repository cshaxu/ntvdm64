/* run16 is the public CreateProcess CLI composition, never a VDM worker.
 * Windows identifies the resolved image. XP owns CheckVDM. This entry owns executable discovery, broker startup, task
 * submission and broker receipt waits. NTSRV owns worker creation/rollback. */
#include <nt.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/include/base_client.h"
#include "common/base_srv/base_rpc_client.h"
#include "common/base_srv/scope.h"
#include "frontend_scope.h"
#include "launch_options.h"
#include "image_classification.h"
#include "lib-win32/process-image/application.h"
#include "common/protocol/command_environment.h"
#include "compat/include/system_root.h"
#include "compat/include/guest_environment.h"
#include "common/protocol/frontend_lifecycle.h"
#include <shellapi.h>
#include <stdio.h>
#include <wchar.h>

BOOL BaseCreateVDMEnvironment(PWCHAR environment, ANSI_STRING *ansi,
                              UNICODE_STRING *unicode);
BOOL BaseDestroyVDMEnvironment(ANSI_STRING *ansi, UNICODE_STRING *unicode);

/* Derive the guest root from the authenticated service, which can live in
 * another install. Keep the launcher's own SystemRoot and environment. */
static DWORD project_environment(ANSI_STRING *ansi,UNICODE_STRING *unicode)
{
    HANDLE server;
    WCHAR root[MAX_PATH];
    DWORD length=ARRAYSIZE(root),error=OpenNtBaseClientBrokerProcess(&server);
    if(error)return error;
    if(!QueryFullProcessImageNameW(server,0,root,&length))error=GetLastError();
    CloseHandle(server);
    if(error)return error;
    for(int i=0;i<2;i++) {
        PWSTR slash=wcsrchr(root,L'\\');
        if(!slash)return ERROR_BAD_PATHNAME;
        *slash=0;
    }

    static const WCHAR prefix[]=L"WIN16DIR=";
    PWSTR source=GetEnvironmentStringsW();
    if(!source)return GetLastError();
    PCWSTR end=source;
    while(*end)end+=wcslen(end)+1;
    size_t extra=ARRAYSIZE(prefix)+wcslen(root);
    PWSTR block=HeapAlloc(GetProcessHeap(),0,(end-source+extra+1)*sizeof(WCHAR));
    if(block) {
        PWSTR dst=block;
        for(PCWSTR p=source;p<end;) {
            size_t n=wcslen(p)+1;
            if(_wcsnicmp(p,prefix,ARRAYSIZE(prefix)-1) &&
               _wcsnicmp(p,L"NTVDM_FRONTEND_CAPABILITY=",26) &&
               _wcsnicmp(p,L"NTVDM_EXECUTION_CONSOLE=",24) &&
               _wcsnicmp(p,CONSOLE_COMMAND_STREAMS_WENTRY,ARRAYSIZE(CONSOLE_COMMAND_STREAMS_WENTRY)-1)) {
                memcpy(dst,p,n*sizeof(WCHAR));
                dst+=n;
            }
            p+=n;
        }
        swprintf_s(dst,extra,L"%s%s",prefix,root);
        dst[extra]=0;
        if(!BaseCreateVDMEnvironment(block,ansi,unicode))error=GetLastError();
        HeapFree(GetProcessHeap(),0,block);
    } else error=ERROR_NOT_ENOUGH_MEMORY;
    FreeEnvironmentStringsW(source);
    return error;
}

/* Only bootstrap may be retried. Never replay a task submission. */
static DWORD connect_broker(void)
{
    ULONGLONG deadline=GetTickCount64()+OPENNT_LIFECYCLE_GRACE_MS;
    PROCESS_INFORMATION child={0};
    DWORD first=0,error;
    for(;;) {
        ULONGLONG now=GetTickCount64();
        if(now>=deadline){error=ERROR_TIMEOUT;break;}
        error=NtvdmBaseConnectExecution((DWORD)(deadline-now));
        if(error!=RPC_S_SERVER_UNAVAILABLE && error!=ERROR_ACCESS_DENIED &&
            !(child.hProcess && error==RPC_S_NO_INTERFACES))break;
        if(!child.hProcess) {
            WCHAR broker[MAX_PATH],command[40];
            STARTUPINFOW startup={sizeof(startup)};
            first=error;
            error=compat_product_path_w(L"system32\\ntsrv.exe",broker,ARRAYSIZE(broker));
            if(!error)error=broker_package_check_image(broker);
            if(error)break;
            swprintf_s(command,ARRAYSIZE(command),L"ntsrv.exe --id=%lu",broker_run16_id);
            if(!CreateProcessW(broker,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&child))
                return GetLastError();
            CloseHandle(child.hThread);
        }
        now=GetTickCount64();
        if(now>=deadline){error=ERROR_TIMEOUT;break;}
        DWORD wait=WaitForSingleObject(child.hProcess,(DWORD)min(50u,deadline-now));
        if(wait==WAIT_TIMEOUT)continue;
        if(wait==WAIT_FAILED)error=GetLastError();
        else {
            DWORD code;
            if(!GetExitCodeProcess(child.hProcess,&code) || !code)error=ERROR_PROCESS_ABORTED;
            else error=code==RPC_S_DUPLICATE_ENDPOINT ? first : code;
        }
        break;
    }
    if(child.hProcess)CloseHandle(child.hProcess);
    return error;
}

static DWORD wait_wow_startup(HANDLE parent)
{
    HANDLE ready=NULL,server=NULL,events[3];
    BOOL started=FALSE;
    DWORD error,wait,result=0;
    error=OpenNtBaseClientWowStartup(parent,&ready,&started);
    if (error) return error;
    error=OpenNtBaseClientBrokerProcess(&server);
    if(error){CloseHandle(ready);return error;}
    events[0]=server;events[1]=ready;events[2]=parent;
    wait=started ? WAIT_OBJECT_0+1 : WaitForMultipleObjects(ARRAYSIZE(events),events,FALSE,
        INFINITE);
    if (wait==WAIT_FAILED) error=GetLastError();
    else if(wait==WAIT_OBJECT_0)error=ERROR_INVALID_HANDLE;
    CloseHandle(server);
    CloseHandle(ready); ready=NULL;
    if (error) return OpenNtBaseClientFailure(error);
    /* Completion can race the first query/wait. Re-read the latched result
     * before consuming the original parent result or declaring load failure. */
    error=OpenNtBaseClientWowStartup(parent,&ready,&started);
    if (ready) CloseHandle(ready);
    if (error) return error;
    if (started) return ERROR_SUCCESS;
    if (WaitForSingleObject(parent,0)!=WAIT_OBJECT_0) return ERROR_INVALID_STATE;
    if (!BaseCheckForVDM(parent,&result)) return GetLastError();
    /* Shared WOW's original zero completion is not a successful InitTask.
     * No exact guest LoadModule error is available at this interface. */
    return result ? result : ERROR_DLL_INIT_FAILED;
}

static DWORD launch_vdm(ULONG binary,PCWSTR application,PCWSTR command,run16_frontend_scope *scope,
    BOOL exclusive,BOOL wait_target,PCWSTR directory)
{
    BASE_API_MSG message={0};
    ANSI_STRING ansi={0};
    UNICODE_STRING unicode={0};
    STARTUPINFOW startup={sizeof(startup)};
    ULONG task=0;
    HANDLE parent=NULL,worker=NULL,cap=run16_frontend_scope_capability(scope);
    BOOL dos=(binary & ~BINARY_SUBTYPE_MASK)==BINARY_TYPE_DOS;
    BOOL nested=run16_frontend_scope_has_execution(scope);
    BOOL console=nested || GetConsoleCP();
    DWORD flags=run16_frontend_scope_creation_flags(scope)&NATIVE_HOOK_FORCE_DOS;
    if((binary&BINARY_SUBTYPE_MASK)==BINARY_TYPE_DOS_PIF || (dos && exclusive && !nested))
        flags|=CREATE_NEW_CONSOLE;
    if(binary==BINARY_TYPE_SEPWOW)flags|=CREATE_SEPARATE_WOW_VDM;

    DWORD result=project_environment(&ansi,&unicode);
    if(result)goto done;
    if(!dos) {
        PSTR guest=NULL;
        DWORD bytes=0;
        result=common_guest_environment_root(ansi.Buffer,ansi.Length,NULL,&guest,&bytes);
        if(result)goto done;
        RtlFreeAnsiString(&ansi);
        ansi.Buffer=guest;
        ansi.Length=(USHORT)bytes;
        ansi.MaximumLength=(USHORT)(bytes+1u);
    }
    /* The modern host PEB is not an alias for XP process parameters. */
    GetStartupInfoW(&startup);
    startup.dwFlags|=STARTF_USESTDHANDLES;
    startup.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
    startup.hStdOutput=GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError=GetStdHandle(STD_ERROR_HANDLE);
    if(!BaseCheckVDM(binary,application,command,directory,&ansi,&message,&task,flags,console,&startup)) {
        result=GetLastError();
        goto done;
    }
    switch(message.u.CheckVDM.VDMState) {
    case VDM_PRESENT_AND_READY:
        parent=message.u.CheckVDM.WaitObjectForParent;
        if(dos) {
            result=cap ? OpenNtBaseClientRequestFrontend(cap) : ERROR_INVALID_STATE;
            if(result && result!=ERROR_ALREADY_EXISTS)goto done;
        }
        break;
    case VDM_NOT_PRESENT:
        result=OpenNtBaseClientStartVdmWorker(unicode.Buffer,unicode.Length/sizeof(WCHAR),
            (startup.dwFlags&STARTF_USESHOWWINDOW) ? startup.wShowWindow : SW_SHOWDEFAULT,
            cap,&worker,&parent);
        if(result)goto done;
        break;
    default:result=ERROR_INVALID_DATA;goto done;
    }
    if(!dos) {
        result=wait_wow_startup(parent);
        if(result || !wait_target)goto done;
    }
    /* Broker receipt covers shared task completion and exclusive worker exit. */
    result=run16_wait_direct_event(parent);
    if(!result && !BaseCheckForVDM(parent,&result))result=GetLastError();
done:
    if(parent && parent!=worker)CloseHandle(parent);
    if(worker)CloseHandle(worker);
    BaseDestroyVDMEnvironment(&ansi,&unicode);
    return result;
}

static BOOL WINAPI launcher_control(DWORD event)
{
    /* The child/VDM receives the same Console event and owns its response.
     * Keep the parent wait alive to return that task's actual completion.
     * A handler (unlike the NULL ignore attribute) is not inherited. */
    return event == CTRL_C_EVENT || event == CTRL_BREAK_EVENT;
}

static DWORD launch_native(run16_frontend_scope *scope,PCWSTR application,PCWSTR command,DWORD type,BOOL wait)
{
    WCHAR directory[32768];
    DWORD n=GetCurrentDirectoryW(ARRAYSIZE(directory),directory);
    if(!n || n>=ARRAYSIZE(directory))return ERROR_PATH_NOT_FOUND;
    PWSTR environment=GetEnvironmentStringsW();
    if(!environment)return GetLastError();
    run16_native_start start={0};
    start.application=application;
    start.command=command;
    start.directory=directory;
    start.environment=environment;
    /* Preserve the worker-local console mask alongside real redirected handles. */
    start.console_mask=run16_frontend_scope_console_mask(scope);
    static const DWORD streams[]={STD_INPUT_HANDLE,STD_OUTPUT_HANDLE,STD_ERROR_HANDLE};
    for(unsigned i=0;i<3;i++) {
        DWORD mode;
        start.standard[i]=GetStdHandle(streams[i]);
        if(GetConsoleMode(start.standard[i],&mode))start.console_mask|=1u<<i;
    }
    DWORD error=run16_frontend_scope_launch_native(scope,&start,type);
    FreeEnvironmentStringsW(environment);
    if(error || !wait)return error;
    DWORD result,completed;
    error=run16_frontend_scope_wait_native(scope,&result,&completed);
    return error ? error : result;
}

/* Consume the one-hop COMMAND context before launching anything else.
 * Never infer a DOS drive from a physical path shared by several aliases. */
static PCWSTR take_command_directory(WCHAR *pair, DWORD capacity)
{
    WCHAR current[MAX_PATH], *host;
    DWORD n=GetEnvironmentVariableW(CONSOLE_COMMAND_CWD_W,pair,capacity);
    if (!n) return NULL;
    SetEnvironmentVariableW(CONSOLE_COMMAND_CWD_W,NULL);
    if (n>=capacity || !(host=wcschr(pair,L'|'))) return NULL;
    *host++=0;
    if (!((pair[0]>=L'A' && pair[0]<=L'Z') || (pair[0]>=L'a' && pair[0]<=L'z')) ||
        pair[1]!=L':' || pair[2]!=L'\\') return NULL;
    n=GetCurrentDirectoryW(ARRAYSIZE(current),current);
    return n && n<ARRAYSIZE(current) && !_wcsicmp(current,host) ? pair : NULL;
}

static BOOL own_console(void)
{
    DWORD pid;
    return GetConsoleProcessList(&pid,1)==1 && pid==GetCurrentProcessId();
}

static DWORD detach_wow_console(void)
{
    static const DWORD streams[]={STD_INPUT_HANDLE,STD_OUTPUT_HANDLE,STD_ERROR_HANDLE};
    BOOL attached[3];
    DWORD mode;
    for(unsigned i=0;i<3;i++)attached[i]=GetConsoleMode(GetStdHandle(streams[i]),&mode);
    if(!FreeConsole())return GetLastError();
    for(unsigned i=0;i<3;i++)
        if(attached[i] && !SetStdHandle(streams[i],NULL))return GetLastError();
    return 0;
}

/* Resolve once under the caller's filesystem view. COMSPEC remains a
 * synchronous console transaction even if its image is a GUI subsystem. */
static DWORD dispatch(const run16_launch_options *options,run16_frontend_seed *seed,
    PCWSTR caller_directory,run16_frontend_scope **scope)
{
    static PCWSTR const suffixes[]={L".com",L".exe",L".bat",L".pif",NULL};
    WCHAR app[MAX_PATH],normalized[MAX_PATH+MAXIMUM_VDM_COMMAND_LENGTH+8],shell[ARRAYSIZE(normalized)];
    PCWSTR command=options->command;
    BOOL exclusive=own_console(),via_shell=FALSE;
    DWORD type,native=0,binary=0;
    DWORD error=win32_resolve_command(&command,suffixes,app,ARRAYSIZE(app),normalized,ARRAYSIZE(normalized));
    if(error)return error;
    if(*app && GetBinaryTypeW(app,&type)) {
        if((seed->context.creation_flags & NATIVE_HOOK_FORCE_DOS) &&
            (type==SCS_WOW_BINARY || type==SCS_OS216_BINARY))type=SCS_DOS_BINARY;
        switch(type) {
        case SCS_DOS_BINARY:binary=BINARY_TYPE_DOS;break;
        case SCS_PIF_BINARY:binary=BINARY_TYPE_DOS|BINARY_TYPE_DOS_PIF;break;
        case SCS_WOW_BINARY:binary=BINARY_TYPE_WIN16;break;
        case SCS_32BIT_BINARY:case SCS_64BIT_BINARY:break;
        default:return ERROR_NOT_SUPPORTED;
        }
    } else if(!*app || run16_classify_native_launch_type(app,&native)) {
        DWORD n=GetEnvironmentVariableW(L"COMSPEC",app,ARRAYSIZE(app));
        if(!n)return GetLastError();
        if(n>=ARRAYSIZE(app) || swprintf_s(shell,ARRAYSIZE(shell),L"\"%s\" /c %s",app,command)<0)
            return ERROR_FILENAME_EXCED_RANGE;
        command=shell;
        native=0;
        via_shell=TRUE;
    }
    BOOL wow=binary==BINARY_TYPE_WIN16;
    if(wow && exclusive && own_console()) {
        error=detach_wow_console();
        if(error)return error;
    }
    if(!binary && !native) {
        error=run16_classify_native_launch_type(app,&native);
        if(error)return error;
    }
    BOOL text=binary ? !wow : via_shell || OpenNtBaseNativeLaunchTypeIsText(native);
    error=connect_broker();
    if(!error)error=run16_frontend_scope_begin_seeded(scope,seed,!text,text && exclusive);
    if(error)return error;
    if(!binary)return launch_native(*scope,app,command,native,text || options->wait);
    if(wow && (run16_frontend_scope_creation_flags(*scope)&CREATE_SEPARATE_WOW_VDM))
        binary=BINARY_TYPE_SEPWOW;
    return launch_vdm(binary,app,command,*scope,exclusive,options->wait,
        !wow && run16_frontend_scope_has_execution(*scope) ? caller_directory : NULL);
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE previous,PWSTR command,int show)
{
    run16_frontend_scope *scope=NULL;
    run16_frontend_seed seed={0};
    run16_launch_options options;
    WCHAR pair[2*MAX_PATH+2];
    PCWSTR directory=take_command_directory(pair,ARRAYSIZE(pair));
    (void)instance;(void)previous;(void)show;
    if(!run16_parse_launch_options(command,&options)) {
        fputs("Usage: run16.exe [--id=N] [--wait] <binary> [arguments]\n",stderr);
        return ERROR_INVALID_PARAMETER;
    }
    DWORD result=run16_frontend_seed_read(&seed);
    if(!result) {
        broker_run16_id=seed.found ? seed.context.run16_id : options.run16_id;
        result=SetConsoleCtrlHandler(launcher_control,TRUE) ?
            dispatch(&options,&seed,directory,&scope) : GetLastError();
    }
    DWORD restored=run16_frontend_scope_finish(scope);
    DWORD failure=OpenNtBaseClientFailure(0);
    run16_frontend_scope_end(scope);
    OpenNtBaseClientDisconnectCurrent();
    run16_frontend_seed_release(&seed);
    return (int)(failure ? failure : result ? result : restored);
}
