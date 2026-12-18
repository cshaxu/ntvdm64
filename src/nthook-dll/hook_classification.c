/* Use the same system classifier as the launcher on the resolved path. */
#include "nthook-dll/hook.h"
#include "lib-win32/process-image/native_image.h"
DWORD nthook_legacy_type(DWORD candidate,DWORD flags,DWORD *type)
{
    if(candidate!=SCS_DOS_BINARY && candidate!=SCS_WOW_BINARY && candidate!=SCS_PIF_BINARY &&
       !(candidate==SCS_OS216_BINARY && (flags & NATIVE_HOOK_FORCE_DOS)))
        return ERROR_NOT_SUPPORTED;
    *type=candidate;return ERROR_SUCCESS;
}
DWORD nthook_legacy_type_flags(PCWSTR application,DWORD flags,DWORD *type)
{
    DWORD candidate;
    if(!application || !type)return ERROR_INVALID_PARAMETER;
    if(!GetBinaryTypeW(application,&candidate))return GetLastError();
    return nthook_legacy_type(candidate,flags,type);
}
DWORD nthook_native_subsystem(HANDLE child,DWORD *subsystem)
{
    DWORD machine;
    return win32_native_process_image(child,&machine,subsystem);
}
