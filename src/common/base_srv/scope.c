/* Process-local BaseSrv endpoint and package scope. */
#include "common/base_srv/scope_internal.h"
#include "lib-win32/process-image/resource_id.h"
#include <wchar.h>

DWORD broker_package_check_image(PCWSTR path)
{
    return win32_match_resource_id(BROKER_PACKAGE_RESOURCE,path);
}

BOOL broker_rpc_token_scope(HANDLE token, broker_rpc_scope *scope)
{
    TOKEN_STATISTICS stats;
    DWORD bytes;
    if (!GetTokenInformation(token,TokenStatistics,&stats,sizeof(stats),&bytes) ||
        !GetTokenInformation(token,TokenSessionId,&scope->session,sizeof(scope->session),&bytes)) return FALSE;
    scope->logon=stats.AuthenticationId;
    scope->valid=TRUE;
    return TRUE;
}

BOOL broker_rpc_capture_scope(broker_rpc_scope *scope)
{
    static const WCHAR hex[]=L"0123456789abcdef";
    WCHAR package[2*sizeof(GUID)+1];
    const BYTE *id;
    if (!scope) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    ZeroMemory(scope,sizeof(*scope));
    id=win32_local_resource_id(BROKER_PACKAGE_RESOURCE);
    if (!id || !broker_rpc_token_scope(GetCurrentProcessToken(),scope))return FALSE;
    for (unsigned i=0;i<sizeof(GUID);++i) {
        package[2*i]=hex[id[i]>>4];
        package[2*i+1]=hex[id[i]&15];
    }
    package[2*sizeof(GUID)]=0;
    swprintf_s(scope->endpoint,ARRAYSIZE(scope->endpoint),L"ntvdm-basesrv-%lu-%08lx-%08lx-%ls",
        scope->session,(ULONG)scope->logon.HighPart,scope->logon.LowPart,package);
    return TRUE;
}
