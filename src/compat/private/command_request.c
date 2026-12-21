#include "compat/include/mvdm_command_launch_request.h"
#include "compat/include/command_services.h"
#include <stdlib.h>
#include <string.h>

DWORD ntvdm_console_handle_kind(HANDLE);
static __declspec(thread) struct {
    DWORD mask;
    HANDLE value[3];
} redirects;

BOOL opennt_command_set_std_handle(DWORD key,HANDLE stream)
{
    DWORD slot=STD_INPUT_HANDLE-key;
    if(slot>=3){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    redirects.value[slot]=stream;
    if(stream==GetStdHandle(key))redirects.mask&=~(1u<<slot);
    else redirects.mask|=1u<<slot;
    return TRUE;
}
LPSTARTUPINFOA opennt_command_child_startup(LPSTARTUPINFOA in,LPSTARTUPINFOA out)
{
    if(!redirects.mask || !in || !out)return in;
    *out=*in;
    HANDLE *fields[]={&out->hStdInput,&out->hStdOutput,&out->hStdError};
    for(unsigned i=0;i<3;i++){
        if(redirects.mask&(1u<<i))*fields[i]=redirects.value[i];
        else if(!(in->dwFlags&STARTF_USESTDHANDLES))*fields[i]=GetStdHandle(STD_INPUT_HANDLE-i);
    }
    out->dwFlags|=STARTF_USESTDHANDLES;
    return out;
}
void ntvdm_command_launch_destroy(ntvdm_command_launch *p)
{
    if(!p)return;
    for(unsigned i=0;i<3;i++)if(p->streams[i])CloseHandle(p->streams[i]);
    free(p);
}
DWORD ntvdm_command_launch_prepare(unsigned service,const char *cmd,const char *env,size_t bytes,
    const char *cwd,const HANDLE streams[3],ntvdm_command_launch **out)
{
    if(!out)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    if(!cmd || !*cmd || !env || !streams || !cwd || service>MVDM_COMMAND_SERVICE_EXECUTE)
        return ERROR_INVALID_PARAMETER;
    if(!((cwd[0] && cwd[1]==':' && (cwd[2]=='\\' || cwd[2]=='/')) ||
        (cwd[0]=='\\' && cwd[1]=='\\')))return ERROR_BAD_PATHNAME;
    if(bytes<2 || bytes>MAXDWORD/2 || env[bytes-1] || env[bytes-2])return ERROR_INVALID_DATA;
    for(size_t i=0;i<bytes-2;i++)if(!env[i] && !env[i+1])return ERROR_INVALID_DATA;
    size_t c=strlen(cmd)+1,d=strlen(cwd)+1;
    if(c>32768 || d>32768)return ERROR_FILENAME_EXCED_RANGE;
    ntvdm_command_launch *p=calloc(1,sizeof(*p)+bytes+c+d);
    if(!p)return ERROR_NOT_ENOUGH_MEMORY;
    p->service=service;
    p->command=memcpy(p+1,cmd,c);
    p->directory=memcpy(p->command+c,cwd,d);
    p->environment=memcpy(p->directory+d,env,bytes);
    HANDLE self=GetCurrentProcess();
    for(unsigned i=0;i<3;i++){
        HANDLE h=streams[i];
        DWORD kind=ntvdm_console_handle_kind(h);
        DWORD error=ERROR_INVALID_HANDLE;
        if(h && h!=INVALID_HANDLE_VALUE && (!kind || kind==(i?2u:1u))){
            if(DuplicateHandle(self,h,self,&p->streams[i],0,FALSE,DUPLICATE_SAME_ACCESS)){
                if(kind)p->console_mask|=1u<<i;
                continue;
            }
            error=GetLastError();
        }
        ntvdm_command_launch_destroy(p);
        return error;
    }
    *out=p;
    return ERROR_SUCCESS;
}
