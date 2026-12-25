#include "compat/include/guest_environment.h"
#include "compat/base/pif_path_interface.h"
#include <stdlib.h>
#include <string.h>

int mvdm_softpc_config_path_to_ansi(char *s,uint32_t limit)
{
    WCHAR unicode[MAX_PATH+12];
    char ansi[ARRAYSIZE(unicode)];
    if(!s || limit>sizeof ansi || !memchr(s,0,limit))return FALSE;
    int count=MultiByteToWideChar(CP_OEMCP,MB_ERR_INVALID_CHARS,s,-1,unicode,ARRAYSIZE(unicode));
    int bytes=count?WideCharToMultiByte(CP_ACP,0,unicode,count,ansi,limit,NULL,NULL):0;
    if(bytes)memcpy(s,ansi,bytes);
    return bytes!=0;
}

int mvdm_softpc_project_wow_initial_environment(char **env,WORD *length,WORD spare)
{
    PSTR block=NULL;
    DWORD size=0,error=ERROR_INVALID_PARAMETER;
    if(env && *env && length)error=compat_guest_fs_common_guest_environment_root(*env,*length,NULL,&block,&size);
    if(!error){
        error=ERROR_BUFFER_OVERFLOW;
        if(size+spare<=0x7fff){
            char *buf=realloc(*env,size);
            error=buf?0:ERROR_NOT_ENOUGH_MEMORY;
            if(buf){*env=memcpy(buf,block,size);*length=(WORD)size;}
        }
        HeapFree(GetProcessHeap(),0,block);
    }
    if(error)SetLastError(error);
    return error==0;
}
