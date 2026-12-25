#pragma once
#include <windows.h>
#include <stdint.h>
enum { COMPAT_VM_DEVICE_BOP=0xb2 };
typedef struct {uint32_t status,value,serial_low,serial_high;} compat_vm_bridge_result;
BOOL compat_vm_services_initialize(void (**)(void));
void compat_vm_bridge_bop(uint32_t,uint32_t,uint32_t,uint32_t,int,compat_vm_bridge_result *);
