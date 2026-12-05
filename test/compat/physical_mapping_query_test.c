/* B-only serialized mapping model; fabricated host addresses are never dereferenced. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <errno.h>
#include "compat/include/host_context.h"
#include "compat/include/physical_mapping_host.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}}while(0)
typedef struct {unsigned dst,src,count;} alias;
typedef struct {uint32_t pages[64];alias aliases[32];unsigned n;} model;
static unsigned queries;static uint32_t digest=2166136261u;
static int verify(model *m,unsigned owner,uint32_t address){
 uint32_t t=address,got=0;uint8_t *out=(void*)1;unsigned i;uintptr_t expected=0;
 for(i=0;i<m->n;i++){alias *a=&m->aliases[i];if(address>=a->dst*4096 && address-a->dst*4096<a->count*4096){t=a->src*4096+address-a->dst*4096;break;}}
 if((t>>12)<64 && m->pages[t>>12])expected=m->pages[t>>12]+(t&4095);
 SetLastError(12345);errno=EDOM;
 CHECK(mvdm_softpc_physical_mapping_query(address,&got,&out)==(expected!=0));
 CHECK(got==t && (uintptr_t)out==expected);CHECK(GetLastError()==12345 && errno==EDOM);
 digest=(digest^got)*16777619u;digest=(digest^(uint32_t)(uintptr_t)out)*16777619u;queries++;
 (void)owner;return 0;
}
int main(void){
 compat_host_context owners[2]={{0}};model models[2]={{0}};unsigned step,i,o=0;uint32_t rng=37,t;uint8_t *out;
 CHECK(!mvdm_softpc_physical_mapping_query(UINT32_MAX,&t,&out));CHECK(t==UINT32_MAX && out==NULL);
 owners[0].state=COMPAT_HOST_CONTEXT_ACTIVE;
 CHECK(compat_host_context_bind(&owners[0]));
 CHECK(VdmMapDosMemory(1,2,1)==0);
 CHECK(!mvdm_softpc_physical_mapping_query(4097,&t,&out));CHECK(t==8193 && out==NULL);
 CHECK(!mvdm_softpc_physical_mapping_query(4097,NULL,NULL));
 mvdm_softpc_physical_mapping_release();
 CHECK(!mvdm_softpc_physical_mapping_query(4097,&t,&out));CHECK(t==4097 && out==NULL);
 CHECK(compat_host_context_unbind(&owners[0]));compat_host_context_dispose(&owners[0]);
 for(i=0;i<2;i++){owners[i].state=COMPAT_HOST_CONTEXT_ACTIVE;CHECK(compat_host_context_bind(&owners[i]));CHECK(mvdm_softpc_physical_mapping_initialize((void*)(uintptr_t)(0x10000000+i*0x1000000),64*4096));CHECK(compat_host_context_unbind(&owners[i]));}
 for(step=0;step<1000;step++){
  model *m;unsigned dst,src,count,j,action;
  rng=rng*1664525u+1013904223u;o=(rng>>31)&1;m=&models[o];CHECK(compat_host_context_bind(&owners[o]));
  dst=(rng>>4)%12;src=(rng>>12)%62;count=1+((rng>>20)&1);action=step%5;
  if(action==0||action==1){
   CHECK(VdmMapDosMemory(dst,src,count)==0);
   for(j=0;j<m->n;j++)if(m->aliases[j].dst==dst && m->aliases[j].count==count)break;
   if(j==m->n){CHECK(m->n<32);for(j=m->n;j>0;j--)m->aliases[j]=m->aliases[j-1];m->n++;}
   m->aliases[j].dst=dst;m->aliases[j].src=src;m->aliases[j].count=count;
  }else if(action==2){
   for(j=0;j<m->n;j++)if(m->aliases[j].dst==dst && m->aliases[j].count==count)break;
   CHECK(VdmUnmapDosMemory(dst,count)==(j<m->n?0:(int32_t)0xc0000225u));
   if(j<m->n){for(;j+1<m->n;j++)m->aliases[j]=m->aliases[j+1];m->n--;}
  }else{
   uint32_t base=action==3?0x30000000+o*0x1000000:0x10000000+o*0x1000000+src*4096;
   VdmSetPhysRecStructs(base,src*4096,count*4096);
   for(j=0;j<count;j++)m->pages[src+j]=action==3?base+j*4096:0;
  }
  for(i=0;i<65;i++){CHECK(!verify(m,o,i*4096));CHECK(!verify(m,o,i*4096+4095));}
  CHECK(!verify(m,o,UINT32_MAX));
  out=(void*)1;CHECK(!mvdm_softpc_physical_mapping_query(0,&t,NULL));
  CHECK(mvdm_softpc_physical_mapping_query(0,NULL,&out)==mvdm_softpc_physical_mapping_resolve(t,&out));
  CHECK(compat_host_context_unbind(&owners[o]));
 }
 for(o=0;o<2;o++){CHECK(compat_host_context_bind(&owners[o]));mvdm_softpc_physical_mapping_release();mvdm_softpc_physical_mapping_release();CHECK(!mvdm_softpc_physical_mapping_query(0,&t,&out));CHECK(t==0 && out==NULL);CHECK(compat_host_context_unbind(&owners[o]));compat_host_context_dispose(&owners[o]);}
 printf("MODEL steps=1000 owners=2 queries=%u digest=%08x PASS\n",queries,digest);return 0;
}
