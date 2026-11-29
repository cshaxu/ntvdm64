#ifndef COMPAT_DPMI_HOST_H
#define COMPAT_DPMI_HOST_H
#include "dpmi_services.h"

/* XP public/sdk/inc/nti386.h:492-496; absent from the modern SDK. */
typedef struct _LDT_INFORMATION {
    ULONG Start;
    ULONG Length;
    LDT_ENTRY LdtEntries[1];
} PROCESS_LDT_INFORMATION, *PPROCESS_LDT_INFORMATION;

/* Preserve the existing caller signatures and sequencing. */
#define ThreadSetDebugContext (compat_dpmi_current_services()->set_debug_context)
#define mvdm_debugger_read_debug_registers (compat_dpmi_current_services()->read_debug_registers)
#define mvdm_softpc_wow_page_domain_leave_protected (compat_dpmi_current_services()->leave_protected)
#define mvdm_softpc_wow_page_domain_reenter_protected (compat_dpmi_current_services()->reenter_protected)
#endif
