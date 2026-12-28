#pragma once
#include "wow_user_native_call_interface.h"
#define COMPAT_WOW_NATIVE_RETURN(call,fail,tag) \
    compat_wow_user_native_call guard; DWORD last=GetLastError(); \
    if(!compat_wow_user_native_call_begin(&guard)){fail;} \
    __try {SetLastError(last);return (call);} \
    __finally { \
        DWORD result_error=GetLastError(); \
        if(!compat_wow_user_native_call_end(&guard))compat_wow_user_native_call_failed(tag,GetLastError()); \
        SetLastError(result_error); \
    }
