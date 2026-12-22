#include "common/base_srv/scope.h"

__declspec(dllexport) DWORD WINAPI TestInstanceScope(broker_rpc_scope *scope,DWORD id)
{
    broker_run16_id=id;
    return broker_rpc_capture_scope(scope) ? ERROR_SUCCESS : GetLastError();
}
