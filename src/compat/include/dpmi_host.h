#pragma once
#include "dpmi_services.h"
typedef struct { ULONG Start,Length; LDT_ENTRY LdtEntries[1]; } PROCESS_LDT_INFORMATION,*PPROCESS_LDT_INFORMATION;
#define ThreadSetDebugContext (compat_dpmi_current_services()->set_debug_context)
#define mvdm_debugger_read_debug_registers (compat_dpmi_current_services()->read_debug_registers)
#define mvdm_softpc_wow_page_domain_leave_protected (compat_dpmi_current_services()->leave_protected)
#define mvdm_softpc_wow_page_domain_reenter_protected (compat_dpmi_current_services()->reenter_protected)
enum { VdmSetLdtEntries=10, VdmSetProcessLdtInfo=11 };
typedef struct { ULONG Selector0,Entry0Low,Entry0Hi,Selector1,Entry1Low,Entry1Hi; } VDMSET_LDT_ENTRIES_DATA;
typedef struct { PVOID LdtInformation; ULONG LdtInformationLength; } VDMSET_PROCESS_LDT_INFO_DATA;
