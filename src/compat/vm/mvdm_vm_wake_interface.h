#pragma once
#include <windows.h>
#include "../console/console_io_interface.h"
typedef struct {uint32_t vm;uint64_t generation;} compat_vm_wake_identity;
DWORD compat_vm_wake_register(uint32_t,uint64_t);
DWORD compat_vm_wake_retire(uint32_t,uint64_t);
void compat_vm_wake_reset(void);
DWORD compat_vm_wake_publish(uint32_t,uint64_t);
DWORD compat_vm_wake_take(compat_vm_wake_identity *);
DWORD compat_vm_wake_generation(uint32_t,uint64_t *);
DWORD compat_vm_wake_return_input(uint32_t,uint64_t,const compat_console_io_input *,uint32_t);
DWORD compat_vm_wake_read_input(uint32_t,uint64_t,compat_console_io_input *,BOOL);
