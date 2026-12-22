/* Process-local BaseSrv endpoint scope. */
#include "common/base_srv/scope_internal.h"
#include "lib-win32/process-image/resource_id.h"
#include <wchar.h>

DWORD broker_run16_id;

DWORD broker_package_check_image(PCWSTR path)
{
    return win32_match_version(path);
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
    if (!scope) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    ZeroMemory(scope,sizeof(*scope));
    if (!broker_rpc_token_scope(GetCurrentProcessToken(),scope))return FALSE;
    swprintf_s(scope->endpoint,ARRAYSIZE(scope->endpoint),L"ntvdm-basesrv-%lu-%08lx-%08lx-%lu",
        scope->session,(ULONG)scope->logon.HighPart,scope->logon.LowPart,broker_run16_id);
    return TRUE;
}
