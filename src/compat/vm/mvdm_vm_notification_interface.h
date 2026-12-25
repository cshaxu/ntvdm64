#pragma once
#include <windows.h>
#include <stdint.h>
DWORD compat_vm_notification_open(WORD *);
DWORD compat_vm_notification_ready(void);
DWORD compat_vm_notification_snapshot(uint64_t *);
DWORD compat_vm_notification_post(void);
DWORD compat_vm_notification_acknowledge(uint64_t);
DWORD compat_vm_notification_close(void);
