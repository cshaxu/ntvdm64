#pragma once
#include <stdint.h>
#include <ntrtl.h>
#include "receipt_roles.h"
typedef struct { LIST_ENTRY list; DWORD generation,issued; } broker_vdm_receipts;
DWORD broker_vdm_receipts_initialize(broker_vdm_receipts *,DWORD);
void broker_vdm_receipts_drain(broker_vdm_receipts *);
DWORD broker_vdm_receipt_accept(broker_vdm_receipts *,DWORD,HANDLE,uint32_t *);
DWORD broker_vdm_receipt_resolve(broker_vdm_receipts *,DWORD,DWORD,DWORD,HANDLE *);
DWORD broker_vdm_receipt_take(broker_vdm_receipts *,DWORD,DWORD,DWORD,HANDLE *);
DWORD broker_vdm_receipt_revoke(broker_vdm_receipts *,DWORD,DWORD);
