#pragma once
#include <stdint.h>
int mvdm_softpc_physical_mapping_resolve(uint32_t, uint8_t **);
void mvdm_softpc_physical_mapping_release(void);
void *mvdm_softpc_physical_arena_allocate(uint32_t);
void *mvdm_softpc_physical_arena_initial_commit(void *, uint32_t);
int32_t mvdm_softpc_ems_pool_create(unsigned long *, uint32_t);
void mvdm_softpc_ems_pool_destroy(uint32_t);
void VdmSetPhysRecStructs(unsigned long,unsigned long,unsigned long);
long VdmMapDosMemory(unsigned long,unsigned long,unsigned long);
long VdmUnmapDosMemory(unsigned long,unsigned long);
void *mvdm_softpc_physical_commit(void *,uint32_t);
int mvdm_softpc_physical_decommit(void *,uint32_t);
