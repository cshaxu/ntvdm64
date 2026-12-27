#pragma once
#include <windows.h>

/* The VM provider and executor receive the same simulated device events.
 * Each executable owns its own state. No executor or VM registry lives here. */
void compat_vm_test_start(void);
void compat_vm_test_stop(void);
void compat_vm_test_acknowledge(void);
void compat_vm_test_lock(void);
void compat_vm_test_unlock(void);
extern HANDLE compat_vm_test_application_published;
extern BYTE compat_vm_test_guest_memory[256];
