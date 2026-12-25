#include "compat/command/mvdm_command_launch_request_interface.h"
#include "compat/command/command_services_interface.h"
#include <stdlib.h>
#include <string.h>
DWORD compat_console_handle_kind(HANDLE);
static __declspec(thread) struct {BOOL active;HANDLE handle;} compat_command_overrides[3];
BOOL compat_command_set_std_handle(DWORD code,HANDLE file)
{
    unsigned k=STD_INPUT_HANDLE-code;
    if(k>=3){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    compat_command_overrides[k].handle=file;compat_command_overrides[k].active=file!=GetStdHandle(code);
    return TRUE;
}
LPSTARTUPINFOA compat_command_child_startup(LPSTARTUPINFOA src,LPSTARTUPINFOA copy)
{
    if(!src || !copy || !(compat_command_overrides[0].active || compat_command_overrides[1].active || compat_command_overrides[2].active))return src;
    *copy=*src;
    HANDLE *handles[]={&copy->hStdInput,&copy->hStdOutput,&copy->hStdError};
    for(unsigned k=0;k<3;k++){
        if(compat_command_overrides[k].active)*handles[k]=compat_command_overrides[k].handle;
        else if(!(src->dwFlags&STARTF_USESTDHANDLES))*handles[k]=GetStdHandle(STD_INPUT_HANDLE-k);
    }
    copy->dwFlags|=STARTF_USESTDHANDLES;
    return copy;
}
void compat_command_launch_destroy(compat_command_launch *req)
{
    if(req)for(int k=2;k>=0;k--)if(req->streams[k])CloseHandle(req->streams[k]);
    free(req);
}
DWORD compat_command_launch_prepare(unsigned mode,PCSTR text,PCSTR vars,size_t size,PCSTR dir,
    const HANDLE handles[3],compat_command_launch **result)
{
    if(!result)return ERROR_INVALID_PARAMETER;
    *result=NULL;
    if(!text || !*text || !vars || !dir || !handles || mode>COMPAT_COMMAND_SERVICE_EXECUTE)return ERROR_INVALID_PARAMETER;
    if(strncmp(dir,"\\\\",2) && (!*dir || dir[1]!=':' || (dir[2]!='/' && dir[2]!='\\')))return ERROR_BAD_PATHNAME;
    if(size<2 || size>MAXDWORD/2 || vars[size-2] || vars[size-1])return ERROR_INVALID_DATA;
    for(size_t k=1;k<size-1;k++)if(!vars[k-1] && !vars[k])return ERROR_INVALID_DATA;
    size_t text_size=strlen(text)+1,dir_size=strlen(dir)+1;
    if(text_size>32768 || dir_size>32768)return ERROR_FILENAME_EXCED_RANGE;
    compat_command_launch *req=calloc(1,sizeof *req+size+text_size+dir_size);
    if(!req)return ERROR_NOT_ENOUGH_MEMORY;
    req->service=mode;
    req->environment=memcpy(req+1,vars,size);
    req->directory=memcpy(req->environment+size,dir,dir_size);
    req->command=memcpy(req->directory+dir_size,text,text_size);
    HANDLE proc=GetCurrentProcess();
    for(int k=0;k<3;k++){
        HANDLE h=handles[k];
        DWORD type=compat_console_handle_kind(h),error=0;
        if(!h || h==INVALID_HANDLE_VALUE || (type && type!=(k?2u:1u)))error=ERROR_INVALID_HANDLE;
        else if(!DuplicateHandle(proc,h,proc,req->streams+k,0,FALSE,DUPLICATE_SAME_ACCESS))error=GetLastError();
        if(error){compat_command_launch_destroy(req);return error;}
        if(type)req->console_mask|=1u<<k;
    }
    *result=req;return ERROR_SUCCESS;
}
