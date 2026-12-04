#define WIN32_LEAN_AND_MEAN
#include "include/guest_nt_path.h"
#include "include/guest_fs.h"
#include "include/base_classifier_path.h"
#include <wchar.h>

BOOLEAN NTAPI compat_guest_dos_to_nt_path(PCWSTR input,PUNICODE_STRING output,
    PWSTR *part,struct _RTL_RELATIVE_NAME *relative)
{
    PWSTR guest=NULL,host=NULL;
    DWORD error;BOOLEAN result;
    compat_guest_drives *context=NULL;
    error=compat_guest_fs_select_context(&context);
    if(error){
        if(output)ZeroMemory(output,sizeof(*output));
        if(part)*part=NULL;
        SetLastError(error);return FALSE;
    }
    if(!compat_guest_drives_mask(context))
        return OpenNtBaseDosPathNameToNtPathName_U(input,output,part,relative);
    if(!output){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    error=compat_guest_drives_resolve(context,input,&guest,&host);
    if(error){
        ZeroMemory(output,sizeof(*output));
        if(part)*part=NULL;
        SetLastError(error);return FALSE;
    }
    /* Reuse the existing historical relative-result ABI adapter. It requests
     * only the full native path and clears the old 12-byte relative record,
     * avoiding modern RTL's larger record and host-current-directory handle. */
    result=OpenNtBaseDosPathNameToNtPathName_U(host,output,part,relative);
    error=GetLastError();
    if(result && part && guest[wcslen(guest)-1]==L'\\')*part=NULL;
    compat_guest_drives_free(guest);compat_guest_drives_free(host);
    SetLastError(error);return result;
}
