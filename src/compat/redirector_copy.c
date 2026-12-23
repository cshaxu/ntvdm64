#include "compat/include/mvdm_redirector_guest_copy.h"
#include <lmerr.h>
int mvdm_redirector_worker_copy_from(WORD,WORD,uint8_t *,uint32_t);
int mvdm_redirector_worker_copy_to(WORD,WORD,const uint8_t *,uint32_t);

BOOL mvdm_redirector_cd_name_target(WORD s,WORD o,unsigned i,uint32_t *dest)
{
    DWORD pointers[3];
    if(i>=ARRAYSIZE(pointers))return FALSE;
    if(!mvdm_redirector_worker_copy_from(s,o,(BYTE *)pointers,sizeof(DWORD)*(1+i)))return FALSE;
    *dest=pointers[i];
    return TRUE;
}
BOOL mvdm_redirector_copy_ansi_to_guest(WORD s,WORD o,const char *str,DWORD bytes)
{ return bytes && str && mvdm_redirector_worker_copy_to(s,o,(const BYTE *)str,bytes); }
DWORD mvdm_redirector_copy_wide_to_guest(WORD s,WORD o,PCWSTR text,DWORD capacity)
{
    if(!text)return ERROR_INVALID_ADDRESS;
    int bytes=WideCharToMultiByte(CP_OEMCP,0,text,-1,NULL,0,NULL,NULL);
    if(!bytes)return GetLastError();
    if(capacity<(DWORD)bytes)return NERR_BufTooSmall;
    LPSTR local=LocalAlloc(LMEM_FIXED,bytes);
    if(!local)return ERROR_NOT_ENOUGH_MEMORY;
    int n=WideCharToMultiByte(CP_OEMCP,0,text,-1,local,bytes,NULL,NULL);
    DWORD rc=!n?GetLastError():mvdm_redirector_copy_ansi_to_guest(s,o,local,n)?0:ERROR_INVALID_ADDRESS;
    LocalFree(local);
    return rc;
}
