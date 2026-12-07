/* Selected original classifier, not a suffix/MZ parser. This narrow owned
 * entry is linked by nthook32 without bringing in launcher/service state. */
#include <nt.h>
#include <base_classifier.h>
#include "nthook-dll/hook.h"
#include "lib-win32/process-image/native_image.h"
DWORD nthook_legacy_type_flags(PCWSTR application,DWORD flags,DWORD *type)
{
    DWORD candidate;
    if(!application || !type)return ERROR_INVALID_PARAMETER;
    if(!OpenNtBaseGetBinaryTypeW(application,&candidate))return GetLastError();
    if(candidate!=SCS_DOS_BINARY && candidate!=SCS_WOW_BINARY && candidate!=SCS_PIF_BINARY &&
       !(candidate==SCS_OS216_BINARY && (flags & NATIVE_HOOK_FORCE_DOS)))
        return ERROR_NOT_SUPPORTED;
    *type=candidate;return ERROR_SUCCESS;
}
DWORD nthook_legacy_type(PCWSTR application,DWORD *type)
{ return nthook_legacy_type_flags(application,0,type); }
DWORD nthook_native_subsystem(HANDLE child,DWORD *subsystem)
{
    DWORD machine;
    return win32_native_process_image(child,&machine,subsystem);
}
