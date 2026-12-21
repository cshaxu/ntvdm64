#pragma once
/* Preserve the native result and last error across USER lock restoration,
 * including a nested callback or an exceptional exit. */
#define WOW_NATIVE_RETURN(expr,rejected,site) \
    wow_user_native_call scope; DWORD saved=GetLastError(); \
    if(!wow_user_native_call_begin(&scope)){rejected;} \
    __try { SetLastError(saved); return (expr); } \
    __finally { \
        saved=GetLastError(); \
        if(!wow_user_native_call_end(&scope))wow_user_native_call_failed(site,GetLastError()); \
        SetLastError(saved); \
    }
