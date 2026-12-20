#ifndef MVDM_SOFTPC_WOW_PAGE_DOMAIN_H
#define MVDM_SOFTPC_WOW_PAGE_DOMAIN_H
#include "compat/include/wow_page_domain.h"

/* Worker-private lifecycle and publication operations. */
/*
 * Finite worker-owned carrier for the original NT shared-user-data mapping
 * and PMODE32 client ABI. It owns no USER objects and does not handle page
 * faults: CPU40 still owns translation and DPMI still owns protected/real
 * mode transition semantics.
 */
int __cdecl mvdm_softpc_wow_page_domain_enter(void);

void __cdecl mvdm_softpc_wow_page_domain_leave_protected(void);

int __cdecl mvdm_softpc_wow_page_domain_reenter_protected(void);

/* Select the worker WOW descriptor view only after original W32Init has
 * completed. The caller remains responsible for original WOW dispatch. */
int __cdecl mvdm_softpc_wow_page_domain_activate_wow_context(void);

/* Recognize the active descriptor view derived from this DOSX GDT. */
int __cdecl mvdm_softpc_wow_page_domain_owns_gdt(unsigned long dosx_gdt);

/* SoftPC's original host mouse boundary supplies the final guest virtual
 * coordinates before guest mouse processing. Publish only that already
 * transformed value into USER16's direct shared cursor field. */
int __cdecl mvdm_softpc_wow_page_domain_publish_cursor(long x, long y);

/* Sample live native geometry/styles and numeric child control IDs before
 * returning to guest code. Top-level menu graph publication is separate.
 * Reject retired/reused identities; retain the existing guest allocation. */
int __cdecl mvdm_softpc_wow_page_domain_refresh_window(unsigned long window);

#endif
