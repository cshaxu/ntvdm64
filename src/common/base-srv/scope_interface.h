#pragma once
#include <windows.h>
#include <rpc.h>
#include <wchar.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct common_base_srv_broker_rpc_scope {
    LUID logon;
    DWORD session;
    BOOL valid;
    WCHAR endpoint[128];
} common_base_srv_broker_rpc_scope;
BOOL common_base_srv_broker_rpc_token_scope(HANDLE token,common_base_srv_broker_rpc_scope *scope);
extern DWORD common_base_srv_broker_run16_id;
DWORD common_base_srv_broker_package_check_image(PCWSTR image);
BOOL common_base_srv_broker_rpc_capture_scope(common_base_srv_broker_rpc_scope *scope);
static __inline BOOL common_base_srv_broker_parse_id(PCWSTR arg,size_t length,DWORD *result)
{
    DWORD n=0;
    if(length<6 || wmemcmp(arg,L"--id=",5))return FALSE;
    for(size_t pos=5;pos<length;pos++) {
        DWORD d=arg[pos]-L'0';
        if(d>=10 || n>(MAXDWORD-d)/10)return FALSE;
        n=10*n+d;
    }
    *result=n;
    return TRUE;
}
static __inline BOOL common_base_srv_broker_parse_startup_id(const char *arg)
{
    WCHAR wide[16];
    int size=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,arg,-1,wide,ARRAYSIZE(wide));
    return size>0 && common_base_srv_broker_parse_id(wide,size-1,&common_base_srv_broker_run16_id);
}
#ifdef __cplusplus
}
#endif
