/* Process-local BaseSrv endpoint and package scope. */
#include "common/base_srv/scope_internal.h"
#include "lib-win32/process-image/resource_id.h"

DWORD broker_package_check_image(PCWSTR path)
{
    return win32_match_resource_id(BROKER_PACKAGE_RESOURCE,path);
}

static BOOL broker_package_identity(WCHAR output[BROKER_PACKAGE_ID_HEX_CHARS+1u])
{
    static const WCHAR hex[]=L"0123456789abcdef";
    const BYTE *id=win32_local_resource_id(BROKER_PACKAGE_RESOURCE);
    if (!id) return FALSE;
    for (unsigned i=0;i<sizeof(GUID);++i) {
        output[2*i]=hex[id[i]>>4];
        output[2*i+1]=hex[id[i]&15];
    }
    output[BROKER_PACKAGE_ID_HEX_CHARS]=0;
    return TRUE;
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
    HANDLE token;
    BOOL result;
    DWORD error;
    if (!scope) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    ZeroMemory(scope,sizeof(*scope));
    if (!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token)) return FALSE;
    result=broker_rpc_token_scope(token,scope);
    if (result && !broker_package_identity(scope->package_id)) {
        scope->valid=FALSE;
        result=FALSE;
    }
    error=GetLastError();
    CloseHandle(token);
    SetLastError(error);
    return result;
}
