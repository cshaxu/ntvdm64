#pragma once
#include <windows.h>
#include <rpc.h>
#include <wchar.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct broker_rpc_scope {
    LUID logon;
    DWORD session;
    BOOL valid;
    WCHAR endpoint[128];
} broker_rpc_scope;
extern DWORD broker_run16_id;
BOOL broker_rpc_capture_scope(broker_rpc_scope *scope);
DWORD broker_package_check_image(PCWSTR path);

static __inline BOOL broker_parse_id(PCWSTR text,size_t length,DWORD *id)
{
    if(length<=5 || wcsncmp(text,L"--id=",5))return FALSE;
    DWORD value=0;
    for(size_t i=5;i<length;i++) {
        DWORD digit=text[i]-L'0';
        if(digit>9 || value>(MAXDWORD-digit)/10)return FALSE;
        value=value*10+digit;
    }
    *id=value;
    return TRUE;
}

static __inline BOOL broker_parse_startup_id(const char *arg)
{
    WCHAR text[16];
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,arg,-1,text,ARRAYSIZE(text));
    return n && broker_parse_id(text,n-1,&broker_run16_id);
}
#ifdef __cplusplus
}
#endif
