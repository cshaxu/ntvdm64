#include "include/guest_environment.h"
#include <string.h>
#include <stdlib.h>
#include "include/system_root.h"

static DWORD project_root(PCSTR input,DWORD bytes,PCSTR root,
    PSTR *output,DWORD *output_bytes,BOOL boot,WORD comspec_bytes)
{
    static const char prefix[]="SYSTEMROOT=";
    DWORD offset=0;
    size_t kept=0,entry,root_bytes,total;
    PSTR copy,destination;
    PCSTR end;
    if(!output || !output_bytes)return ERROR_INVALID_PARAMETER;
    *output=NULL;*output_bytes=0;
    if(!input || bytes<2 || input[bytes-1] || input[bytes-2] ||
        !root || !*root)return ERROR_INVALID_PARAMETER;
    while(offset<bytes && input[offset]) {
        end=memchr(input+offset,0,bytes-offset);
        if(!end)return ERROR_INVALID_PARAMETER;
        entry=(size_t)(end-(input+offset))+1u;
        if(_strnicmp(input+offset,prefix,sizeof(prefix)-1u))kept+=entry;
        offset+=(DWORD)entry;
    }
    /* Only terminators may remain, not hidden trailing entries. */
    while(offset<bytes)if(input[offset++])return ERROR_INVALID_PARAMETER;
    root_bytes=strlen(root);
    /* Original KRNL386 concatenates \SYSTEM directly to this base. A package
     * at a drive root must yield Z:\SYSTEM, not Z:\\SYSTEM (DOS module lookup
     * does not accept that doubled separator). WIN16DIR stays unchanged. */
    while(root_bytes && (root[root_bytes-1u]=='\\' || root[root_bytes-1u]=='/'))--root_bytes;
    if(!root_bytes)return ERROR_INVALID_PARAMETER;
    total=kept+sizeof(prefix)-1u+root_bytes+2u;
    if(total>=65535u || (boot && total+comspec_bytes>=0x8000u))
        return ERROR_BUFFER_OVERFLOW;
    copy=boot ? calloc(total,1) : HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,total+1u);
    if(!copy)return ERROR_NOT_ENOUGH_MEMORY;
    destination=copy;
    for(offset=0;input[offset];offset+=(DWORD)entry) {
        entry=strlen(input+offset)+1u;
        if(_strnicmp(input+offset,prefix,sizeof(prefix)-1u)) {
            memcpy(destination,input+offset,entry);destination+=entry;
        }
    }
    memcpy(destination,prefix,sizeof(prefix)-1u);destination+=sizeof(prefix)-1u;
    memcpy(destination,root,root_bytes);
    *output=copy;*output_bytes=(DWORD)total;
    return ERROR_SUCCESS;
}

DWORD common_guest_environment_root(PCSTR input,DWORD bytes,PCSTR root,
    PSTR *output,DWORD *output_bytes)
{
    return project_root(input,bytes,root,output,output_bytes,FALSE,0);
}

/* WOW's kernel obtains SYSTEMROOT from the initial guest PDB, before the
 * first submitted Win16 record. Keep the original saved/native environment
 * untouched: only replace the finished guest MULTI_SZ before its copy. */
int mvdm_softpc_project_wow_initial_environment(char **environment,WORD *bytes,WORD comspec_bytes)
{
    char root[MAX_PATH],short_root[MAX_PATH],*projected=NULL;
    DWORD error,length,projected_bytes=0;
    if(!environment || !*environment || !bytes){SetLastError(ERROR_INVALID_PARAMETER);return 0;}
    error=compat_system_root_a(root,sizeof(root));
    if(error){SetLastError(error);return 0;}
    length=GetShortPathNameA(root,short_root,sizeof(short_root));
    if(!length)return 0;
    if(length>=sizeof(short_root)){SetLastError(ERROR_FILENAME_EXCED_RANGE);return 0;}
    error=project_root(*environment,*bytes,short_root,&projected,&projected_bytes,
                       TRUE,comspec_bytes);
    if(error){SetLastError(error);return 0;}
    free(*environment);
    *environment=projected;*bytes=(WORD)projected_bytes;
    return 1;
}
