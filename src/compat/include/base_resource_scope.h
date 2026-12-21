#pragma once
#include "vdm_receipt.h"
typedef struct { CRITICAL_SECTION *lock; broker_vdm_receipts *table; } OPENNT_BASE_RECEIPT_ROUTE;
typedef struct scope OPENNT_BASE_RESOURCE_SCOPE;
struct scope {
    broker_vdm_receipts *streams;
    OPENNT_BASE_RECEIPT_ROUTE reservation,resident;
    DWORD generation,role,*next;
};
void OpenNtBaseInitializeResourceScope(OPENNT_BASE_RESOURCE_SCOPE *,broker_vdm_receipts *,DWORD,DWORD,DWORD *);
OPENNT_BASE_RESOURCE_SCOPE *OpenNtBaseBindResources(OPENNT_BASE_RESOURCE_SCOPE *);
NTSTATUS OpenNtBaseDeliverScopedWait(OPENNT_BASE_RESOURCE_SCOPE *,HANDLE,uint32_t *);
