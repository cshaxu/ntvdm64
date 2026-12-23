#pragma once
#define WOW_NATIVE_RETURN(call,fail,tag) \
    wow_user_native_call guard; DWORD last=GetLastError(); \
    if(!wow_user_native_call_begin(&guard)){fail;} \
    __try {SetLastError(last);return (call);} \
    __finally { \
        DWORD result_error=GetLastError(); \
        if(!wow_user_native_call_end(&guard))wow_user_native_call_failed(tag,GetLastError()); \
        SetLastError(result_error); \
    }
