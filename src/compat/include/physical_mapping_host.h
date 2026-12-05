#ifndef COMPAT_PHYSICAL_MAPPING_HOST_H
#define COMPAT_PHYSICAL_MAPPING_HOST_H

#include <stdint.h>

/* Source-shaped replacement for the NT4 PhysicalPageREC remap seam. The
 * original Win32/x86 ABI carries its process-local HostAddress directly. */
void mvdm_softpc_physical_mapping_release(void);
/* Keep the historical external seam spelling and fixed-width argument ABI.
 * The selected SoftPC host calls it after its original SAS reservation; the
 * adapter binds or retires the session-owned physical-page mapping. */
void VdmSetPhysRecStructs(uint32_t host_address, uint32_t intel_address,
    uint32_t byte_count);
/* Bind the original EMS mapping call ABI to native shared views.
 * These page numbers always name guest physical 4 KiB pages; they are not
 * host pointers and therefore do not use an identity service. */
int32_t VdmMapDosMemory(uint32_t dos_intel_page, uint32_t vdm_intel_page,
    uint32_t page_count);
int32_t VdmUnmapDosMemory(uint32_t dos_intel_page, uint32_t page_count);
int mvdm_softpc_physical_mapping_translate(uint32_t intel_address,
    uint32_t *translated_address_out);
int mvdm_softpc_physical_mapping_resolve(uint32_t intel_address,
    uint8_t **host_byte_out);
/* One synchronous alias/remap lookup with one captured current owner.
 * The translated physical address remains available for ordinary RAM fallback. */
int mvdm_softpc_physical_mapping_query(uint32_t intel_address,
    uint32_t *translated_address_out, uint8_t **host_byte_out);
/* The original nt_emm fast path can use a single native pointer only when
 * no byte in its span enters a session-owned EMS alias. */
int mvdm_softpc_physical_mapping_span_is_aliased(uint32_t intel_address,
    uint32_t byte_count);


/* Arena and pool resources belong to the mapping owner. */
void *mvdm_softpc_physical_arena_allocate(uint32_t size);
void *mvdm_softpc_physical_arena_initial_commit(void *base, uint32_t size);
int32_t mvdm_softpc_ems_pool_create(unsigned long *guest_address, uint32_t size);
void mvdm_softpc_ems_pool_destroy(uint32_t guest_address);

#endif
