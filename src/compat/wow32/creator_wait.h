#include "native_return.h"
#include "wow_user_native_call.h"
static DWORD WINAPI creator_wait(DWORD n,const HANDLE *array,BOOL every,DWORD ms) {
    WOW_NATIVE_RETURN(WaitForMultipleObjects(n,array,every,ms),
        wow_user_native_call_failed("creator.wait",GetLastError()),"creator.resume")
}
#define WaitForMultipleObjects creator_wait
