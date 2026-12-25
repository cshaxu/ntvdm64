#include "lib-win32/process-image/resource_id_interface.h"
#include "scope_internal.h"
DWORD broker_run16_id;

BOOL broker_rpc_token_scope(HANDLE token,broker_rpc_scope *scope)
{
    if(!scope) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    scope->valid=FALSE;
    TOKEN_STATISTICS stats;
    DWORD used;
    if(!GetTokenInformation(token,TokenStatistics,&stats,sizeof(stats),&used) ||
       !GetTokenInformation(token,TokenSessionId,&scope->session,sizeof(scope->session),&used))return FALSE;
    scope->logon=stats.AuthenticationId;
    scope->valid=TRUE;
    return TRUE;
}
BOOL broker_rpc_capture_scope(broker_rpc_scope *scope)
{
    if(!broker_rpc_token_scope(GetCurrentProcessToken(),scope))return FALSE;
    scope->valid=swprintf_s(scope->endpoint,ARRAYSIZE(scope->endpoint),L"ntvdm-basesrv-%lu-%08lx-%08lx-%lu",
        scope->session,(DWORD)scope->logon.HighPart,scope->logon.LowPart,broker_run16_id)>0;
    return scope->valid;
}
DWORD broker_package_check_image(PCWSTR path) { return lib_win32_process_image_match_version(path); }
