#pragma once
#include "compat/include/wow_hard_error.h"
compat_wow_hard_error_fn ntvdm_present_hard_error;
typedef struct {
    WORD descriptors[3];
    UINT source_slots[3], count, default_slot, cancel_slot;
} mvdm_wow_hard_error_buttons;
BOOL mvdm_wow_hard_error_decode_buttons(const WORD *, mvdm_wow_hard_error_buttons *);
NTSTATUS mvdm_wow_hard_error_present(NTSTATUS, ULONG, ULONG, PULONG_PTR, ULONG, PULONG, int *);
