#pragma once
#include "../base/vdm_receipt_interface.h"
typedef struct { CRITICAL_SECTION *lock; compat_base_broker_vdm_receipts *table; } compat_server_base_receipt_route;
typedef struct compat_server_scope compat_server_base_resource_scope;
struct compat_server_scope {
    compat_base_broker_vdm_receipts *streams;
    compat_server_base_receipt_route reservation,resident;
    DWORD generation,role,*next;
};
void compat_server_base_initialize_resource_scope(compat_server_base_resource_scope *,compat_base_broker_vdm_receipts *,DWORD,DWORD,DWORD *);
compat_server_base_resource_scope *compat_server_base_bind_resources(compat_server_base_resource_scope *);
NTSTATUS compat_server_base_deliver_scoped_wait(compat_server_base_resource_scope *,HANDLE,uint32_t *);
