#pragma once
#include <stdint.h>
#include "../xp-abi/ntrtl.h"
#include "receipt_roles_interface.h"
typedef struct { LIST_ENTRY list; DWORD generation,issued; } compat_base_broker_vdm_receipts;
DWORD compat_base_broker_vdm_receipts_initialize(compat_base_broker_vdm_receipts *,DWORD);
void compat_base_broker_vdm_receipts_drain(compat_base_broker_vdm_receipts *);
DWORD compat_base_broker_vdm_receipt_accept(compat_base_broker_vdm_receipts *,DWORD,HANDLE,uint32_t *);
DWORD compat_base_broker_vdm_receipt_resolve(compat_base_broker_vdm_receipts *,DWORD,DWORD,DWORD,HANDLE *);
DWORD compat_base_broker_vdm_receipt_take(compat_base_broker_vdm_receipts *,DWORD,DWORD,DWORD,HANDLE *);
DWORD compat_base_broker_vdm_receipt_revoke(compat_base_broker_vdm_receipts *,DWORD,DWORD);
