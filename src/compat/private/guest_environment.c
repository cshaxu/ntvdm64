#include "compat/include/guest_environment.h"
#include "compat/include/pif_path.h"
#include <stdlib.h>
#include <string.h>

int mvdm_softpc_config_path_to_ansi(char *path,uint32_t capacity)
{
    WCHAR wide[MAX_PATH+12];
    char converted[MAX_PATH+12];
    if(!path||!capacity||capacity>ARRAYSIZE(wide)||!memchr(path,0,capacity))return 0;
    if(!MultiByteToWideChar(CP_OEMCP,MB_ERR_INVALID_CHARS,path,-1,wide,ARRAYSIZE(wide)))return 0;
    int n=WideCharToMultiByte(CP_ACP,0,wide,-1,converted,capacity,NULL,NULL);
    if(!n)return 0;
    memcpy(path,converted,n);
    return 1;
}

int mvdm_softpc_project_wow_initial_environment(char **block,WORD *bytes,WORD extra)
{
    char *projected=NULL;
    DWORD size;
    if(!block||!bytes||!*block){SetLastError(ERROR_INVALID_PARAMETER);return 0;}
    DWORD err=common_guest_environment_root(*block,*bytes,NULL,&projected,&size);
    if(err){SetLastError(err);return 0;}
    if(size+extra>0x7fff)err=ERROR_BUFFER_OVERFLOW;
    else{
        char *replacement=realloc(*block,size);
        if(!replacement)err=ERROR_NOT_ENOUGH_MEMORY;
        else{memcpy(replacement,projected,size);*block=replacement;*bytes=(WORD)size;}
    }
    HeapFree(GetProcessHeap(),0,projected);
    if(err)SetLastError(err);
    return !err;
}
