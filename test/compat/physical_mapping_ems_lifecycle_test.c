#include "physical_mapping_fixture.h"
int main(void) {
 compat_host_context owner={0};uint8_t *base;ULONG pool;unsigned k,j;DWORD before,after;MEMORY_BASIC_INFORMATION info;LARGE_INTEGER t0,t1,f;
 CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t0);
 owner.state=COMPAT_HOST_CONTEXT_ACTIVE;CHECK(compat_host_context_bind(&owner));base=mvdm_softpc_physical_arena_allocate(0x200000);CHECK(base);
 CHECK(mvdm_softpc_physical_arena_initial_commit(base,0x110000));CHECK(mvdm_softpc_ems_pool_create(&pool,0x8000)==0);
 CHECK(mvdm_softpc_physical_commit(base+0x120000,4096)==base+0x120000);base[0x120000]=0x35;CHECK(mvdm_softpc_physical_decommit(base+0x120000,4096));
 for(k=0;k<32;k++){
  CHECK(mvdm_softpc_physical_commit(base+pool,16384)==base+pool);
  CHECK(mvdm_softpc_physical_commit(base+pool+16384,16384)==base+pool+16384);
  CHECK(VdmMapDosMemory(224,pool/4096,4)==0);CHECK(VdmMapDosMemory(228,pool/4096,4)==0);
  ((volatile uint8_t *)base)[0xe0000]=0x5a;CHECK(((volatile uint8_t *)base)[0xe4000]==0x5a);
  CHECK(mvdm_softpc_physical_decommit(base+pool,16384));CHECK(VirtualQuery(base+0xe4000,&info,sizeof info)&&info.State==MEM_RESERVE);
  CHECK(VdmUnmapDosMemory(224,4)==0);CHECK(VdmMapDosMemory(224,pool/4096+4,4)==0);((volatile uint8_t *)base)[0xe0000]=0xa5;
  CHECK(mvdm_softpc_physical_commit(base+pool,16384)==base+pool);
  for(j=0;j<16384;j++)CHECK(((volatile uint8_t *)base)[0xe4000+j]==0);
  CHECK(((volatile uint8_t *)base)[0xe0000]==0xa5);CHECK(mvdm_softpc_physical_decommit(base+pool,16384));CHECK(mvdm_softpc_physical_decommit(base+pool+16384,16384));
  CHECK(VdmUnmapDosMemory(224,4)==0);CHECK(VdmUnmapDosMemory(228,4)==0);
 }
 mvdm_softpc_ems_pool_destroy(pool);CHECK(compat_host_context_unbind(&owner));compat_host_context_dispose(&owner);
 CHECK(GetProcessHandleCount(GetCurrentProcess(),&after));CHECK(before==after);QueryPerformanceCounter(&t1);
 printf("INTEGRATED_ADAPTER cycles=32 zero_bytes=524288 normal_commit_decommit=1 retained_alias=1 redirect=1 handle_balance=1 elapsed_ms=%.6f PASS\n",(double)(t1.QuadPart-t0.QuadPart)*1000/f.QuadPart);return 0;
}
