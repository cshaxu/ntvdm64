#pragma once
#include <windows.h>
#include <stdint.h>
DWORD mvdm_vm_notification_open(WORD *);
DWORD mvdm_vm_notification_ready(void);
DWORD mvdm_vm_notification_snapshot(uint64_t *);
DWORD mvdm_vm_notification_post(void);
DWORD mvdm_vm_notification_acknowledge(uint64_t);
DWORD mvdm_vm_notification_close(void);
