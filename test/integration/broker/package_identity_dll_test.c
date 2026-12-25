#include "common/base-srv/scope_interface.h"

__declspec(dllexport) DWORD WINAPI TestInstanceScope(common_base_srv_broker_rpc_scope *scope,DWORD id)
{
    common_base_srv_broker_run16_id=id;
    return common_base_srv_broker_rpc_capture_scope(scope) ? ERROR_SUCCESS : GetLastError();
}
