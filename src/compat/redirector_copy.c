#include "compat/include/mvdm_redirector_guest_copy.h"
#include <lmerr.h>
/* VDMREDIR enters VrDllInitialize directly, without CRT heap startup. */

int mvdm_redirector_worker_copy_from(WORD,WORD,uint8_t *,uint32_t);
int mvdm_redirector_worker_copy_to(WORD,WORD,const uint8_t *,uint32_t);

BOOL mvdm_redirector_cd_name_target(WORD seg,WORD off,unsigned index,uint32_t *target)
{
    uint32_t fields[3];
    if(index>=3 || !mvdm_redirector_worker_copy_from(seg,off,(BYTE *)fields,(index+1)*sizeof(*fields)))
        return FALSE;
    *target=fields[index];
    return TRUE;
}
BOOL mvdm_redirector_copy_ansi_to_guest(WORD seg,WORD off,const char *src,DWORD length)
{
    return src && length && mvdm_redirector_worker_copy_to(seg,off,(const BYTE *)src,length);
}
DWORD mvdm_redirector_copy_wide_to_guest(WORD seg,WORD off,const WCHAR *src,DWORD limit)
{
    if(!src)return ERROR_INVALID_ADDRESS;
    int n=WideCharToMultiByte(CP_OEMCP,0,src,-1,NULL,0,NULL,NULL);
    if(!n)return GetLastError();
    if((DWORD)n>limit)return NERR_BufTooSmall;
    char *buffer=LocalAlloc(LMEM_FIXED,n);
    if(!buffer)return ERROR_NOT_ENOUGH_MEMORY;
    DWORD result=NERR_Success;
    if(!WideCharToMultiByte(CP_OEMCP,0,src,-1,buffer,n,NULL,NULL))result=GetLastError();
    else if(!mvdm_redirector_copy_ansi_to_guest(seg,off,buffer,n))result=ERROR_INVALID_ADDRESS;
    LocalFree(buffer);
    return result;
}
