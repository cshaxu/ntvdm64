#pragma once
#include <windows.h>
#include <stdint.h>
int mvdm_vm_command_enter(BOOL);
DWORD mvdm_vm_ingress_register(uint32_t);
void mvdm_vm_ingress_reset(void);
