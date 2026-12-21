/* Process-local endpoint identity, never a wire record. */
#ifndef BASE_SRV_SCOPE_H
#define BASE_SRV_SCOPE_H
#include <windows.h>
#include <rpc.h>
#define BROKER_PACKAGE_RESOURCE L"NTVDM_PACKAGE_ID"
#ifdef __cplusplus
extern "C" {
#endif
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
