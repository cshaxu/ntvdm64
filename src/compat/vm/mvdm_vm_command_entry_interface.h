#pragma once
#include <windows.h>
#include <stdint.h>
int compat_vm_command_enter(BOOL);
DWORD compat_vm_ingress_register(uint32_t);
void compat_vm_ingress_reset(void);
