#include "common/base_srv/scope.h"

__declspec(dllexport) DWORD WINAPI TestPackageIdentity(broker_rpc_scope *scope)
{
    return broker_rpc_capture_scope(scope) ? ERROR_SUCCESS : GetLastError();
}
