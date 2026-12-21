#pragma once
#include "vdm_receipt.h"
typedef struct { CRITICAL_SECTION *lock; broker_vdm_receipts *table; } OPENNT_BASE_RECEIPT_ROUTE;
typedef struct scope OPENNT_BASE_RESOURCE_SCOPE;
typedef struct { OPENNT_BASE_RESOURCE_SCOPE *scope; } OPENNT_BASE_RESOURCE_BINDING;
struct scope {
    OPENNT_BASE_RESOURCE_BINDING binding;
    HANDLE owner,worker;
    broker_vdm_receipts *streams;
    OPENNT_BASE_RECEIPT_ROUTE reservation,resident;
    DWORD generation,role,*next;
};
void OpenNtBaseInitializeResourceScope(OPENNT_BASE_RESOURCE_SCOPE *,HANDLE,broker_vdm_receipts *,DWORD,DWORD,DWORD *);
const OPENNT_BASE_RESOURCE_BINDING *OpenNtBaseBindResources(const OPENNT_BASE_RESOURCE_BINDING *);
NTSTATUS OpenNtBaseDeliverScopedWait(OPENNT_BASE_RESOURCE_SCOPE *,HANDLE,uint32_t *);
