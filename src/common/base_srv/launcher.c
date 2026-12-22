#include "launcher.h"
#include "common/protocol/command_environment.h"
#include <stdlib.h>
#include <errno.h>

static DWORD locator(PCSTR name,HANDLE *out)
{
    char buf[32],*end;
    DWORD n=GetEnvironmentVariableA(name,buf,sizeof(buf));
    if(!n)return GetLastError()==ERROR_ENVVAR_NOT_FOUND ? 0 : ERROR_INVALID_DATA;
    if(n>=sizeof(buf) || buf[0]=='-')return ERROR_INVALID_DATA;
    errno=0;
    unsigned long long value=_strtoui64(buf,&end,16);
    if(errno || !value || value>UINTPTR_MAX || *end)return ERROR_INVALID_DATA;
    *out=(HANDLE)(UINT_PTR)value;
    return 0;
}

static const DWORD streams[]={STD_INPUT_HANDLE,STD_OUTPUT_HANDLE,STD_ERROR_HANDLE};
static DWORD take_streams(LaunchScope *s)
{
    char value[2];
    DWORD n=GetEnvironmentVariableA(CONSOLE_COMMAND_STREAMS_ENV,value,sizeof(value));
    if(!n)return GetLastError()==ERROR_ENVVAR_NOT_FOUND ? 0 : ERROR_INVALID_DATA;
    if(!SetEnvironmentVariableA(CONSOLE_COMMAND_STREAMS_ENV,NULL))return GetLastError();
    if(!s->nested || n!=1 || *value<'0' || *value>'7')return ERROR_INVALID_DATA;
    s->mask=(DWORD)(*value-'0');
    for(unsigned i=0;i<3;i++)if(s->mask&(1u<<i)){
        HANDLE h=GetStdHandle(streams[i]);
        DWORD flags;
        if(!GetHandleInformation(h,&flags) || GetFileType(h)!=FILE_TYPE_UNKNOWN)return ERROR_INVALID_HANDLE;
    }
    return 0;
}

DWORD launcher_attach(LaunchScope *s,BOOL seeded,HANDLE frontend,HANDLE execution,BOOL text,BOOL own)
{
    DWORD e=0,generation;
    HANDLE root=NULL,restore=NULL;
    if(!seeded){
        e=locator("NTVDM_FRONTEND_CAPABILITY",&frontend);
        if(!e)e=locator("NTVDM_EXECUTION_CONSOLE",&execution);
        if(e)return e;
    }
    if(frontend){
        e=OpenNtBaseClientJoinFrontend(frontend,execution,&root,&generation);
        if(!e)s->capability=frontend;
    }else if(execution)return ERROR_INVALID_DATA;
    else if(text){
        HWND window=GetConsoleWindow();
        if(window && GetParent(window)==HWND_MESSAGE)window=NULL;
        e=OpenNtBaseClientStartFrontend((UINT_PTR)window,!own,&root,&s->capability,&restore);
        s->owned=!e;
    }
    if(root)CloseHandle(root);
    if(restore)CloseHandle(restore);
    if(e)return e;
    s->attached=TRUE;
    s->nested=execution!=NULL;
    return take_streams(s);
}

DWORD launcher_finish(LaunchScope *s)
{
    if(!s->attached)return 0;
    DWORD e=OpenNtBaseClientWaitFrontendConsoleRestored();
    if(s->owned)CloseHandle(s->capability);
    *s=(LaunchScope){0};
    return e;
}

DWORD launcher_wait(HANDLE server,HANDLE receipt)
{
    HANDLE events[2]={server,receipt};
    DWORD e=server?0:OpenNtBaseClientBrokerProcess(events);
    if(e)return e;
    DWORD w=WaitForMultipleObjects(2,events,FALSE,INFINITE);
    e=w==WAIT_OBJECT_0+1 ? 0 : w==WAIT_FAILED ? GetLastError() : ERROR_INVALID_HANDLE;
    if(!server)CloseHandle(events[0]);
    return e;
}

DWORD launcher_native(LaunchScope *s,PCWSTR app,PCWSTR cmd,DWORD type,BOOL wait)
{
    WCHAR cwd[32768];
    DWORD n=GetCurrentDirectoryW(ARRAYSIZE(cwd),cwd);
    if(!n || n>=ARRAYSIZE(cwd))return ERROR_PATH_NOT_FOUND;
    run16_native_start start={.application=app,.command=cmd,.directory=cwd,.console_mask=s->mask};
    for(unsigned i=0;i<3;i++){
        DWORD mode;
        start.standard[i]=GetStdHandle(streams[i]);
        if(GetConsoleMode(start.standard[i],&mode))start.console_mask|=1u<<i;
    }
    LPWCH env=GetEnvironmentStringsW();
    if(!env)return GetLastError();
    start.environment=env;
    HANDLE worker=NULL,target=NULL,receipt=NULL;
    DWORD id=0,code=0,completed,e=OpenNtBaseClientStartNativeWorker(type,&worker);
    if(worker)CloseHandle(worker);
    HANDLE cap=OpenNtBaseNativeLaunchTypeIsText(type) ? s->capability : NULL;
    if(!e)e=launcher_submit(cap,&start,&target,&receipt,&id);
    FreeEnvironmentStringsW(env);
    if(target)CloseHandle(target);
    if(!e && wait){
        e=launcher_wait(NULL,receipt);
        if(!e)e=OpenNtBaseClientFinishNativeRequest(id,&code,&completed);
    }
    if(receipt)CloseHandle(receipt);
    return e ? e : code;
}
