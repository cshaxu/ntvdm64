#include "compat/include/mvdm_command_text.h"
#include "compat/include/guest_fs.h"
static DWORD ansi_text(PCSTR source,ANSI_STRING *a)
{
    UNICODE_STRING w;
    OEM_STRING oem;
    RtlInitString(&oem,source);
    NTSTATUS status=RtlOemStringToUnicodeString(&w,&oem,TRUE);
    if(NT_SUCCESS(status)){
        status=RtlUnicodeStringToAnsiString(a,&w,TRUE);
        RtlFreeUnicodeString(&w);
    }
    return RtlNtStatusToDosError(status);
}
static BOOL terminated(PCSTR block,size_t bytes)
{
    if(!block||bytes<2||bytes>65535)return FALSE;
    for(size_t i=1;i<bytes;i++)if(!block[i]&&!block[i-1])return i==bytes-1;
    return FALSE;
}
DWORD ntvdm_command_prepare_text(PCSTR cmd,PCSTR env,ANSI_STRING *command,ANSI_STRING *environment)
{
    if(!cmd||!command||!environment)return ERROR_INVALID_PARAMETER;
    *command=*environment=(ANSI_STRING){0};
    DWORD err=ansi_text(cmd,command);
    if(err||!env)return err;
    const compat_command_services *s=compat_command_current_services();
    if(!s)err=ERROR_INVALID_STATE;
    else if(!s->transform_environment((char *)env,environment))err=ERROR_NOT_ENOUGH_MEMORY;
    else if(!terminated(environment->Buffer,environment->Length))err=ERROR_INVALID_DATA;
    if(err){RtlFreeAnsiString(command);RtlFreeAnsiString(environment);}
    return err;
}
DWORD ntvdm_command_launch_prepare_guest(const mvdm_command_capture_view *v,const HANDLE defaults[3],ntvdm_command_launch **out)
{
    if(!out)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    if(!v||!defaults||!v->directory)return ERROR_INVALID_PARAMETER;
    if(!terminated(v->environment,v->environment_bytes))return ERROR_INVALID_DATA;
    ANSI_STRING cmd,env,dir={0};
    DWORD err=ntvdm_command_prepare_text(v->command,v->environment,&cmd,&env);
    if(err)return err;
    char cwd[MAX_PATH*2],mapped[MAX_PATH*2+256];
    PCSTR command=cmd.Buffer;
    if(compat_guest_fs_active()){
        WCHAR name[MAX_PATH],host[MAX_PATH];
        if(!MultiByteToWideChar(CP_OEMCP,0,v->directory,-1,name,MAX_PATH)||
           !guest_path_pair(name,NULL,host))err=GetLastError();
        else{
            DWORD attr=GetFileAttributesW(host);
            if(attr==INVALID_FILE_ATTRIBUTES)err=GetLastError();
            else if(!(attr&FILE_ATTRIBUTE_DIRECTORY))err=ERROR_DIRECTORY;
            else if(!guest_host_ansi(host,cwd,sizeof(cwd)))err=GetLastError();
        }
        if(!err&&!v->service){
            err=guest_map_command(command,v->environment,CP_ACP,mapped,sizeof(mapped));
            command=mapped;
        }
    }else err=ansi_text(v->directory,&dir);
    if(!err){
        HANDLE streams[3];
        for(unsigned i=0;i<3;i++)streams[i]=v->standard_handles[i]==MAXDWORD?defaults[i]:(HANDLE)(ULONG_PTR)v->standard_handles[i];
        err=ntvdm_command_launch_prepare(v->service,command,env.Buffer,env.Length,dir.Buffer?dir.Buffer:cwd,streams,out);
    }
    RtlFreeAnsiString(&cmd);RtlFreeAnsiString(&env);RtlFreeAnsiString(&dir);
    return err;
}
