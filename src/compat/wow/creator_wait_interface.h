#include "native_return_interface.h"
#include "wow_user_native_call_interface.h"
static DWORD WINAPI compat_wow_creator_wait(DWORD n,const HANDLE *array,BOOL every,DWORD ms) {
    COMPAT_WOW_NATIVE_RETURN(WaitForMultipleObjects(n,array,every,ms),
        compat_wow_user_native_call_failed("creator.wait",GetLastError()),"creator.resume")
}
#define WaitForMultipleObjects compat_wow_creator_wait
