#include "native_return.h"
#include "wow_user_native_call.h"
static DWORD WINAPI creator_wait(DWORD count, const HANDLE *objects,BOOL all,DWORD timeout) {
    WOW_NATIVE_RETURN(WaitForMultipleObjects(count,objects,all,timeout),
        wow_user_native_call_failed("creator.wait",GetLastError()),"creator.resume")
}
#define WaitForMultipleObjects creator_wait
