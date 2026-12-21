#include "wow_user_native_call.h"
static DWORD WINAPI creator_wait(DWORD count, const HANDLE *objects,BOOL all,DWORD timeout) {
    DWORD result, error=GetLastError();
    wow_user_native_call call;
    if(!wow_user_native_call_begin(&call,NULL))
        wow_user_native_call_failed("creator.wait",GetLastError());
    __try {
        SetLastError(error);
        result=WaitForMultipleObjects(count,objects,all,timeout);
    } __finally {
        error=GetLastError();
        if(!wow_user_native_call_end_no_publication(&call))
            wow_user_native_call_failed("creator.resume",GetLastError());
        SetLastError(error);
    }
    return result;
}
#define WaitForMultipleObjects creator_wait
