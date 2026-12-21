#pragma once
#include <windows.h>
#include "console_io.h"
typedef struct {uint32_t vm;uint64_t generation;} mvdm_vm_wake_identity;
DWORD mvdm_vm_wake_register(uint32_t,uint64_t);
DWORD mvdm_vm_wake_retire(uint32_t,uint64_t);
void mvdm_vm_wake_reset(void);
DWORD mvdm_vm_wake_publish(uint32_t,uint64_t);
DWORD mvdm_vm_wake_take(mvdm_vm_wake_identity *);
DWORD mvdm_vm_wake_generation(uint32_t,uint64_t *);
DWORD mvdm_vm_wake_return_input(uint32_t,uint64_t,const console_io_input *,uint32_t);
DWORD mvdm_vm_wake_read_input(uint32_t,uint64_t,console_io_input *,BOOL);
