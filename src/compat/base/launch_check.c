#include "../xp-abi/nt.h"
#include "../xp-abi/basemsg.h"
#include "../xp-abi/basevdm.h"
#include "../xp-abi/vdmapi.h"
#include "compat/base/base_transport_interface.h"
#include "compat/base/base_client_interface.h"
#include <stdlib.h>
#include <wchar.h>

static PCWSTR compat_base_shorten(PCWSTR path,PWSTR buf)
{
    DWORD n=GetShortPathNameW(path,buf,MAX_PATH);
    return !n || n>=MAX_PATH?path:buf;
}
/* XP BaseCheckVDM searches next to the application before SearchPathW.
 * A companion supplies settings only. Keep the original image and tail. */
static PCWSTR compat_base_companion(PCWSTR file,PWSTR profile)
{
    PCWSTR dot=wcsrchr(file,L'.');
    if(!dot || dot-file>MAX_PATH-5)return NULL;
    WCHAR candidate[MAX_PATH];
    size_t stem=dot-file;
    memcpy(candidate,file,stem*sizeof *file);
    memcpy(candidate+stem,L".pif",sizeof L".pif");
    DWORD attr=GetFileAttributesW(candidate);
    if(attr!=INVALID_FILE_ATTRIBUTES && !(attr&FILE_ATTRIBUTE_DIRECTORY)){
        memcpy(profile,candidate,(stem+5)*sizeof *file);
        return profile;
    }
    PCWSTR name=wcsrchr(candidate,L'\\');
    if(!name)name=wcsrchr(candidate,L':');
    if(!name)return NULL;
    DWORD n=SearchPathW(NULL,name+1,L".pif",MAX_PATH,profile,NULL);
    return n && n<MAX_PATH?profile:NULL;
}
static PCWSTR compat_base_arguments(PCWSTR command)
{
    PCWSTR p=command+wcsspn(command,L" \t");
    BOOL quoted=FALSE;
    for(;*p;p++){
        if(*p=='"')quoted=!quoted;
        if(!quoted && (*p==' ' || *p=='\t'))break;
    }
    return p+wcsspn(p,L" \t");
}
BOOL BaseCheckVDM(ULONG type,PCWSTR file,PCWSTR cmd,PCWSTR cwd,ANSI_STRING *env,BASE_API_MSG *result,
    ULONG *id,DWORD options,BOOL attached,STARTUPINFOW *startup)
{
    BOOL pif=(type&BINARY_SUBTYPE_MASK)==BINARY_TYPE_DOS_PIF;
    if(!file || !cmd || !env || !env->Buffer || !id || !startup || !result || (pif && !(options&CREATE_NEW_CONSOLE))){
        SetLastError(ERROR_INVALID_PARAMETER);return FALSE;
    }
    WCHAR current[MAX_PATH],app[MAX_PATH],dir[MAX_PATH];
    if(!cwd){
        DWORD n=GetCurrentDirectoryW(MAX_PATH,current);
        if(!n)return FALSE;
        if(n>=MAX_PATH){SetLastError(ERROR_FILENAME_EXCED_RANGE);return FALSE;}
        cwd=current;
    }
    WCHAR *hotkey=NULL;
    if(startup->dwFlags&STARTF_USEHOTKEY){
        PCWSTR extra=startup->lpReserved;
        size_t chars=32+(extra?wcslen(extra):0);
        hotkey=malloc(chars*sizeof *hotkey);
        if(!hotkey){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return FALSE;}
        swprintf_s(hotkey,chars,L"hotkey.%lu%ls%ls",HandleToULong(startup->hStdInput),extra?L" ":L"",extra?extra:L"");
        startup->hStdInput=NULL;startup->dwFlags&=~STARTF_USEHOTKEY;
    }
    STARTUPINFOA si;
    C_ASSERT(sizeof si==sizeof *startup);
    memcpy(&si,startup,sizeof si);
    BASE_CHECKVDM_MSG q={.StartupInfo=&si,.CodePage=GetOEMCP(),.dwCreationFlags=options,
        .BinaryType=type&~BINARY_SUBTYPE_MASK,.Env=env->Buffer,.EnvLen=env->Length};
    WCHAR profile[MAX_PATH];
    PCWSTR companion=type==BINARY_TYPE_DOS?compat_base_companion(file,profile):NULL;
    PCWSTR strings[]={compat_base_arguments(cmd),compat_base_shorten(file,app),compat_base_shorten(cwd,dir),startup->lpDesktop,startup->lpTitle,hotkey?hotkey:startup->lpReserved,companion};
    PSTR storage=NULL, *fields[]={&q.CmdLine,&q.AppName,&q.CurDirectory,&q.Desktop,&q.Title,&q.Reserved,&q.PifFile};
    DWORD error=0,total=2;
    USHORT bytes[ARRAYSIZE(strings)]={0};
    for(unsigned i=0;i<ARRAYSIZE(strings);i++)if(strings[i]){
        int n=WideCharToMultiByte(CP_OEMCP,0,strings[i],-1,NULL,0,NULL,NULL);
        if(!n){error=GetLastError();goto cleanup;}
        if(n>65533){error=ERROR_FILENAME_EXCED_RANGE;goto cleanup;}
        bytes[i]=(USHORT)n;total+=n;
    }
    PSTR dst=storage=malloc(total);
    if(!dst){error=ERROR_NOT_ENOUGH_MEMORY;goto cleanup;}
    for(unsigned i=0;i<ARRAYSIZE(strings);i++)if(bytes[i]){
        *fields[i]=dst;
        if(!WideCharToMultiByte(CP_OEMCP,0,strings[i],-1,dst,bytes[i],NULL,NULL)){error=GetLastError();goto cleanup;}
        dst+=bytes[i];
        if(!i){memcpy(dst-1,"\r\n",3);dst+=2;}
    }
    q.CmdLen=bytes[0]+2;q.AppLen=bytes[1];q.CurDirectoryLen=bytes[2];
    q.DesktopLen=bytes[3];q.TitleLen=bytes[4];q.ReservedLen=bytes[5];
    si.lpTitle=q.Title;si.lpReserved=q.Reserved;si.lpDesktop=q.Desktop;
    if(pif){q.PifFile=q.AppName;q.PifLen=q.AppLen;}
    else q.PifLen=bytes[6];
    if(*cwd && cwd[1]==':')q.CurDrive=(USHORT)((*cwd|32)-'a');
    if(type==BINARY_TYPE_WIN16)q.ConsoleHandle=INVALID_HANDLE_VALUE;
    else if(attached && !(options&(CREATE_NEW_CONSOLE|CREATE_SEPARATE_WOW_VDM)))q.ConsoleHandle=(HANDLE)1;
    if(si.dwFlags&STARTF_USESTDHANDLES){q.StdIn=si.hStdInput;q.StdOut=si.hStdOutput;q.StdErr=si.hStdError;}
    const compat_base_transport *ops;
    LONG rc=compat_base_client(&ops);
    if(NT_SUCCESS(rc))rc=ops->check(&q);
    result->ReturnValue=rc;
    if(NT_SUCCESS(rc)){
        *id=result->u.CheckVDM.iTask=q.iTask;
        result->u.CheckVDM.WaitObjectForParent=q.WaitObjectForParent;
        result->u.CheckVDM.VDMState=q.VDMState;
    }else error=rc==STATUS_UNSUCCESSFUL && GetLastError()?GetLastError():RtlNtStatusToDosError(rc);
cleanup:
    free(storage);
    free(hotkey);
    if(error)SetLastError(error);
    return !error;
}
