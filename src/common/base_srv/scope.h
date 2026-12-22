/* Process-local endpoint identity, never a wire record. */
#ifndef BASE_SRV_SCOPE_H
#define BASE_SRV_SCOPE_H
#include <windows.h>
#include <rpc.h>
#include <wchar.h>
#ifdef __cplusplus
extern "C" {
#endif
extern DWORD broker_run16_id;
static __inline BOOL broker_parse_id(PCWSTR option,size_t length,DWORD *id)
{
    DWORD value=0;
    if(length<=5 || wcsncmp(option,L"--id=",5))return FALSE;
    for(size_t i=5;i<length;++i) {
        DWORD digit=option[i]-L'0';
        if(digit>9 || value>(MAXDWORD-digit)/10)return FALSE;
        value=value*10+digit;
    }
    *id=value;
    return TRUE;
}
/* Internal service and VDM command lines use the narrow CRT entry. */
static __inline BOOL broker_parse_startup_id(const char *option)
{
    WCHAR wide[16];
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,option,-1,wide,ARRAYSIZE(wide));
    return n>0 && broker_parse_id(wide,n-1,&broker_run16_id);
}
typedef struct broker_rpc_scope {
    LUID logon;
    DWORD session;
    BOOL valid;
    WCHAR endpoint[128];
} broker_rpc_scope;
DWORD broker_package_check_image(PCWSTR path);
BOOL broker_rpc_capture_scope(broker_rpc_scope *scope);
#ifdef __cplusplus
}
#endif
#endif
