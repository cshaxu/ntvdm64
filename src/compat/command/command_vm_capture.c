#include "compat/command/mvdm_command_text_interface.h"
#include "compat/include/guest_fs.h"

static USHORT compat_command_environment_length(PCSTR p,size_t limit)
{
    if(p && limit<=MAXWORD)
        for(size_t k=1;k<limit;k++)if(!p[k] && !p[k-1])return (USHORT)(k+1);
    return 0;
}
static DWORD compat_command_from_oem(PCSTR s,PANSI_STRING dest)
{
    OEM_STRING input;
    UNICODE_STRING text;
    RtlInitString(&input,s);
    NTSTATUS rc=RtlOemStringToUnicodeString(&text,&input,TRUE);
    if(!NT_SUCCESS(rc))return RtlNtStatusToDosError(rc);
    rc=RtlUnicodeStringToAnsiString(dest,&text,TRUE);
    RtlFreeUnicodeString(&text);
    return NT_SUCCESS(rc)?0:RtlNtStatusToDosError(rc);
}
DWORD compat_command_prepare_text(PCSTR text,PCSTR vars,PANSI_STRING cmd,PANSI_STRING env)
{
    if(!text || !cmd || !env)return ERROR_INVALID_PARAMETER;
    ZeroMemory(cmd,sizeof *cmd);ZeroMemory(env,sizeof *env);
    DWORD rc=compat_command_from_oem(text,cmd);
    if(rc || !vars)return rc;
    const compat_command_services *ops=compat_command_current_services();
    if(!ops)rc=ERROR_INVALID_STATE;
    else if(!ops->transform_environment((char *)vars,env))rc=ERROR_NOT_ENOUGH_MEMORY;
    else {
        /* XP counts replaced variables too. Only copy through the first double NUL. */
        env->Length=compat_command_environment_length(env->Buffer,env->Length);
        if(env->Length)return 0;
        rc=ERROR_INVALID_DATA;
    }
    RtlFreeAnsiString(env);RtlFreeAnsiString(cmd);return rc;
}
static DWORD compat_command_host_directory(PCSTR src,PSTR dst,int cap)
{
    WCHAR logical[MAX_PATH],physical[MAX_PATH];
    if(!MultiByteToWideChar(CP_OEMCP,0,src,-1,logical,MAX_PATH) || !compat_guest_fs_path_pair(logical,NULL,physical))return GetLastError();
    DWORD flags=GetFileAttributesW(physical);
    if(flags==INVALID_FILE_ATTRIBUTES)return GetLastError();
    if(!(flags&FILE_ATTRIBUTE_DIRECTORY))return ERROR_DIRECTORY;
    return compat_guest_fs_host_ansi(physical,dst,cap)?0:GetLastError();
}
DWORD compat_vm_command_launch_prepare_guest(const compat_command_capture_view *src,const HANDLE fallback[3],compat_command_launch **result)
{
    if(!result)return ERROR_INVALID_PARAMETER;
    *result=NULL;
    if(!src || !fallback || !src->directory)return ERROR_INVALID_PARAMETER;
    if(!src->environment_bytes || compat_command_environment_length(src->environment,src->environment_bytes)!=src->environment_bytes)
        return ERROR_INVALID_DATA;
    ANSI_STRING cmd,vars,dir={0};
    DWORD rc=compat_command_prepare_text(src->command,src->environment,&cmd,&vars);
    if(rc)return rc;
    char path[2*MAX_PATH],image[2*MAX_PATH+256];
    BOOL active=compat_guest_fs_active();
    rc=active?compat_command_host_directory(src->directory,path,sizeof path):compat_command_from_oem(src->directory,&dir);
    BOOL map=active && src->service==COMPAT_COMMAND_SERVICE_NONE;
    if(!rc && map)rc=compat_guest_fs_map_command(cmd.Buffer,src->environment,CP_ACP,image,sizeof image);
    if(!rc){
        HANDLE io[3];
        for(int k=0;k<3;k++)io[k]=src->standard_handles[k]==MAXDWORD?fallback[k]:ULongToHandle(src->standard_handles[k]);
        rc=compat_command_launch_prepare(src->service,map?image:cmd.Buffer,vars.Buffer,vars.Length,active?path:dir.Buffer,io,result);
    }
    RtlFreeAnsiString(&dir);RtlFreeAnsiString(&vars);RtlFreeAnsiString(&cmd);
    return rc;
}
