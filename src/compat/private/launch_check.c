#include <nt.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/include/base_client.h"
#include "compat/include/base_transport.h"
#include <wchar.h>
#include <stdlib.h>

static PCWSTR dos_path(PCWSTR value,PWSTR out)
{
    DWORD count=GetShortPathNameW(value,out,MAX_PATH);
    return count && count<MAX_PATH ? out : value;
}
static PCWSTR args_after_image(PCWSTR text)
{
    BOOL quoted=FALSE;
    text+=wcsspn(text,L" \t");
    while(*text && (quoted || (*text!=' ' && *text!='\t'))) {
        if(*text=='"')quoted=!quoted;
        ++text;
    }
    return text+wcsspn(text,L" \t");
}
BOOL BaseCheckVDM(ULONG binary,PCWSTR image,PCWSTR line,PCWSTR dir,ANSI_STRING *env,
    BASE_API_MSG *reply,ULONG *task,DWORD flags,STARTUPINFOW *startup)
{
    BASE_API_MSG m={0};
    BASE_CHECKVDM_MSG *q=&m.u.CheckVDM;
    STARTUPINFOA info;
    WCHAR app[MAX_PATH],cwd[MAX_PATH],shortdir[MAX_PATH];
    WCHAR *hot=NULL;
    DWORD error=ERROR_INVALID_PARAMETER;
    ULONG lengths[6]={0};
    char *bytes=NULL;
    BOOL pif=(binary&BINARY_SUBTYPE_MASK)==BINARY_TYPE_DOS_PIF;
    if(!image || !line || !env || !env->Buffer || !reply || !task || !startup ||
       (pif && !(flags&CREATE_NEW_CONSOLE)))goto done;
    if(!dir){
        DWORD n=GetCurrentDirectoryW(MAX_PATH,cwd);
        if(!n || n>=MAX_PATH){error=n?ERROR_FILENAME_EXCED_RANGE:GetLastError();goto done;}
        dir=cwd;
    }
    PCWSTR fields[]={args_after_image(line),dos_path(image,app),dos_path(dir,shortdir),
        startup->lpDesktop,startup->lpTitle,startup->lpReserved};
    if(startup->dwFlags&STARTF_USEHOTKEY) {
        size_t cap=32+(fields[5]?wcslen(fields[5]):0);
        hot=calloc(cap,sizeof(WCHAR));
        if(!hot){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
        swprintf(hot,cap,L"hotkey.%lu%ls%ls",HandleToUlong(startup->hStdInput),
            fields[5]?L" ":L"",fields[5]?fields[5]:L"");
        fields[5]=hot;
        startup->dwFlags&=~STARTF_USEHOTKEY;
        startup->hStdInput=NULL;
    }
    ULONG total=2;
    for(int i=0;i<6;i++)if(fields[i]) {
        lengths[i]=WideCharToMultiByte(CP_OEMCP,0,fields[i],-1,NULL,0,NULL,NULL);
        if(!lengths[i]){error=GetLastError();goto done;}
        if(lengths[i]>65533){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
        total+=lengths[i];
    }
    bytes=malloc(total);
    if(!bytes){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
    char **dest[]={&q->CmdLine,&q->AppName,&q->CurDirectory,&q->Desktop,&q->Title,&q->Reserved};
    char *p=bytes;
    for(int i=0;i<6;i++)if(fields[i]){
        *dest[i]=p;
        if(!WideCharToMultiByte(CP_OEMCP,0,fields[i],-1,p,lengths[i],NULL,NULL)){error=GetLastError();goto done;}
        p+=lengths[i];
        if(!i){memcpy(p-1,"\r\n",3);p+=2;}
    }
    q->CmdLen=(USHORT)(lengths[0]+2);q->AppLen=(USHORT)lengths[1];q->CurDirectoryLen=(USHORT)lengths[2];
    q->DesktopLen=lengths[3];q->TitleLen=lengths[4];q->ReservedLen=lengths[5];
    if(pif){q->PifFile=q->AppName;q->PifLen=q->AppLen;}
    q->Env=env->Buffer;q->EnvLen=env->Length;
    q->CurDrive=(dir[0] && dir[1]==L':')?(USHORT)((dir[0]&~32)-L'A'):0;
    q->CodePage=GetOEMCP(); q->dwCreationFlags=flags;q->BinaryType=binary&~BINARY_SUBTYPE_MASK;
    q->ConsoleHandle=(binary==BINARY_TYPE_WIN16)?INVALID_HANDLE_VALUE:
        (flags&(CREATE_NEW_CONSOLE|CREATE_SEPARATE_WOW_VDM))?NULL:launcher_current()->ProcessParameters->ConsoleHandle;
    C_ASSERT(sizeof(info)==sizeof(*startup));
    memcpy(&info,startup,sizeof(info));
    info.lpReserved=q->Reserved;info.lpTitle=q->Title;info.lpDesktop=q->Desktop;q->StartupInfo=&info;
    if(info.dwFlags&STARTF_USESTDHANDLES){q->StdIn=info.hStdInput;q->StdOut=info.hStdOutput;q->StdErr=info.hStdError;}
    LONG rc=NtvdmBaseClientCallServer((PCSR_API_MSG)&m,NULL,CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepCheckVDM),sizeof(*q));
    reply->ReturnValue=rc;
    if(!NT_SUCCESS(rc)){error=(rc==STATUS_UNSUCCESSFUL && GetLastError())?GetLastError():RtlNtStatusToDosError(rc);goto done;}
    reply->u.CheckVDM.iTask=*task=q->iTask;
    reply->u.CheckVDM.VDMState=q->VDMState;
    reply->u.CheckVDM.WaitObjectForParent=q->WaitObjectForParent;
    error=0;
done:
    free(bytes);free(hot);
    if(error)SetLastError(error);
    return !error;
}
