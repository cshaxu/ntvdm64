#pragma once
#include <windows.h>
#include <stdint.h>
enum { MVDM_VM_DEVICE_BOP=0xb2 };
typedef struct {uint32_t status,value,serial_low,serial_high;} mvdm_vm_bridge_result;
BOOL ntvdm_vm_services_initialize(void (**)(void));
void mvdm_vm_bridge_bop(uint32_t,uint32_t,uint32_t,uint32_t,int,mvdm_vm_bridge_result *);
