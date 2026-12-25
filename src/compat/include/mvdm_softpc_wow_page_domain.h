#pragma once
#include "../wow/wow_page_domain_interface.h"
int mvdm_softpc_wow_page_domain_enter(void);
void mvdm_softpc_wow_page_domain_leave_protected(void);
int mvdm_softpc_wow_page_domain_reenter_protected(void);
int mvdm_softpc_wow_page_domain_activate_wow_context(void);
int mvdm_softpc_wow_page_domain_owns_gdt(unsigned long);
