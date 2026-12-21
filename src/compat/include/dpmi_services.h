#pragma once
#include <windows.h>
typedef struct {
    BOOL (*set_debug_context)(PULONG);
    BOOL (*read_debug_registers)(USHORT,USHORT,PULONG);
    void (*leave_protected)(void);
    int (*reenter_protected)(void);
} compat_dpmi_services;
BOOL compat_dpmi_install(const compat_dpmi_services *);
const compat_dpmi_services *compat_dpmi_current_services(void);
