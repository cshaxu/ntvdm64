#include "machine.h"
enum { CLIENT=0x40000, VM=0x48000, CALLER=0x49000 };
typedef struct {
 unsigned scenario, query, retire, prior, nested;
 uint32_t vm;
 unsigned hooks, unhooks, registered, enabled, destroyed, live_hooks;
} fixture;
static void services(uc_engine *cpu,uint32_t vector,void *context)
{
 fixture *f=context;
 uint32_t ip=machine_reg(cpu,UC_X86_REG_EIP), service=machine_get(cpu,ip);
 uint8_t frame[108];
 CHECK(vector==0x20);
 switch(service) {
 case 0x10001: machine_set(cpu,UC_X86_REG_EBX,f->vm); break;
 case 0x1008d:
  UC(uc_mem_read(cpu,CLIENT,frame,sizeof(frame)));
  UC(uc_mem_write(cpu,machine_reg(cpu,UC_X86_REG_EDI),frame,sizeof(frame))); break;
 case 0x1008e:
  UC(uc_mem_read(cpu,machine_reg(cpu,UC_X86_REG_ESI),frame,sizeof(frame)));
  UC(uc_mem_write(cpu,CLIENT,frame,sizeof(frame))); break;
 case 0x10082: CHECK(f->nested++==0); break;
 case 0x10086: CHECK(f->nested--==1); break;
 case 0x1004c:
  CHECK(machine_reg(cpu,UC_X86_REG_ECX)==0x1234);
  CHECK(machine_reg(cpu,UC_X86_REG_EDX)==0x5678); break;
 case 0x10085:
  if(machine_word(cpu,CLIENT+0x1c)==0) {
   ++f->query;
   machine_put_word(cpu,CLIENT+0x10,0x3000);
   machine_put_word(cpu,CLIENT+0x18,0x200);
   machine_put(cpu,CLIENT+0x14,123);
   machine_put_word(cpu,CLIENT+0x1c,f->scenario==1?6:0);
   machine_put(cpu,CLIENT+0x2c,f->scenario==1||f->scenario==6?1:0);
  } else {
   CHECK(machine_word(cpu,CLIENT+0x1c)==1);
   CHECK(f->prior==1 && f->vm==VM);
   CHECK(machine_word(cpu,CLIENT+0x10)==0x3000);
   CHECK(machine_word(cpu,CLIENT+0x18)==0x200);
   CHECK(machine_get(cpu,CLIENT+0x14)==123);
   ++f->retire;
   machine_put_word(cpu,CLIENT+0x1c,f->scenario==3?6:0);
   machine_put(cpu,CLIENT+0x2c,f->scenario==3||f->scenario==7?1:0);
  }
  break;
 case 0x1ffff:
  ++f->prior;
  CHECK(f->nested==0);
  CHECK(machine_reg(cpu,UC_X86_REG_EFLAGS)==0x247);
  CHECK(machine_reg(cpu,UC_X86_REG_EAX)==(f->scenario==4?0x22u:0x21u));
  machine_put_word(cpu,CLIENT+0x1c,0x9999);
  machine_set(cpu,UC_X86_REG_EAX,0xdeadbeef);
  machine_set(cpu,UC_X86_REG_EBX,0xbad123);
  machine_set(cpu,UC_X86_REG_EDX,0xabcdef);
  machine_set(cpu,UC_X86_REG_EFLAGS,0x203);
  if(f->scenario==2)f->vm=VM+0x100;
  break;
 default: fprintf(stderr,"unknown service %x\n",service); exit(1);
 }
 machine_set(cpu,UC_X86_REG_EIP,ip+4);
}
static void initialization(uc_engine *cpu,uint32_t vector,void *context)
{
 fixture *f=context;
 const uint32_t ip=machine_reg(cpu,UC_X86_REG_EIP),service=machine_get(cpu,ip);
 uint32_t flags=machine_reg(cpu,UC_X86_REG_EFLAGS)&~1u;
 CHECK(vector==0x20);
 switch(service) {
 case 0x10084: {
  const uint16_t query=machine_word(cpu,CLIENT+0x18);
  CHECK(machine_reg(cpu,UC_X86_REG_EAX)==0x2f);
  CHECK(machine_word(cpu,CLIENT+0x1c)==0xe7a5&&machine_word(cpu,CLIENT+0x10)==0x4c46);
  CHECK(query==++f->query&&query<=3);
  machine_put_word(cpu,CLIENT+0x1c,0x4c46);
  machine_put_word(cpu,CLIENT+0x18,query==2?2:1);
  machine_put_word(cpu,CLIENT+0x10,query==1?0x1122:0x5678);
  machine_put_word(cpu,CLIENT+0x14,query==1?0x3344:0x1234);
  machine_put_word(cpu,CLIENT+4,0x200);
  machine_put_word(cpu,CLIENT,4112);
  break;
 }
 case 0x100a8: machine_set(cpu,UC_X86_REG_EAX,f->scenario==1?0:0x50000);break;
 case 0x10101: machine_set(cpu,UC_X86_REG_EAX,f->scenario==2?0:0x45000);break;
 case 0x10090:
  ++f->hooks;
  CHECK(machine_reg(cpu,UC_X86_REG_EAX)==(f->hooks==1?0x10154u:0x10084u));
  if((f->scenario==3&&f->hooks==1)||((f->scenario==4||f->scenario==8)&&f->hooks==2))flags|=1;
  else {++f->live_hooks;machine_set(cpu,UC_X86_REG_ESI,0x60000);}
  break;
 case 0x100a6: {
  const uint32_t item=machine_get(cpu,machine_reg(cpu,UC_X86_REG_ESP));
  CHECK(f->hooks==2&&f->live_hooks==2); /* No retained descriptor before both hooks. */
  CHECK(machine_get(cpu,item+8)==0x12540&&machine_get(cpu,item+12)==4112);
  ++f->registered;
  machine_set(cpu,UC_X86_REG_EAX,f->scenario>=5&&f->scenario<=7?0:1);
  break;
 }
 case 0x1011c:
  ++f->unhooks;
  if((f->scenario==6&&f->unhooks==1)||
     (f->scenario==7&&f->unhooks==2)||f->scenario==8)flags|=1;
  else {CHECK(f->live_hooks);--f->live_hooks;}
  break;
 case 0x10102:
  CHECK(f->live_hooks==0);++f->destroyed;break;
 case 0x10085:
  CHECK(machine_word(cpu,CLIENT+0x1c)==2);
  CHECK(f->registered==1&&f->live_hooks==2&&f->scenario==0);
  ++f->enabled;machine_put_word(cpu,CLIENT+0x1c,0);machine_put(cpu,CLIENT+0x2c,0);break;
 default: services(cpu,vector,context);return;
 }
 machine_set(cpu,UC_X86_REG_EFLAGS,flags);
 machine_set(cpu,UC_X86_REG_EIP,ip+4);
}

void run_jft_vxd(machine_bytes blob)
{
 uint32_t symbols[8]; memcpy(symbols,blob.data+blob.size-sizeof(symbols),sizeof(symbols));
 for(unsigned scenario=0;scenario<10;++scenario) {
  uc_engine *cpu=machine_open(UC_MODE_32,0x100000);
  UC(uc_mem_write(cpu,0x10000,blob.data,blob.size));
  machine_put(cpu,symbols[1],0x12345678);machine_put(cpu,symbols[2],symbols[3]);
  /* A file open with a 4Ch byte in the caller's stack, then the inverse. */
  const uint32_t owner=scenario>=8?CALLER:CLIENT;
  const uint32_t local=scenario==8?0xc5d94c88u:0xc5d93c88u;
  machine_put(cpu,CALLER+0x1c,local);
  machine_put(cpu,CALLER+0x10,0xc0250e9a);
  fixture f={0};f.scenario=scenario;f.vm=VM;
  machine_put(cpu,VM+8,CLIENT);
  uc_hook hook;UC(uc_hook_add(cpu,&hook,UC_HOOK_INTR,(void *)(uintptr_t)services,&f,1,0));
  machine_set(cpu,UC_X86_REG_EBP,owner);
  machine_set(cpu,UC_X86_REG_EAX,scenario==4?0x22:0x21);
  machine_set(cpu,UC_X86_REG_EFLAGS,0x247);
  machine_put_word(cpu,CLIENT+0x1c,scenario==5?0x3100:scenario==8?0x3da0:0x4c00);
  machine_call32(cpu,symbols[0]);
  CHECK(f.prior==1 && f.nested==0);
  CHECK(machine_reg(cpu,UC_X86_REG_EBP)==owner);
  CHECK(machine_get(cpu,CALLER+0x1c)==local);
  CHECK(machine_get(cpu,CALLER+0x10)==0xc0250e9a);
  CHECK(f.query==(scenario==4||scenario==5||scenario==8?0u:1u));
  CHECK(f.retire==(scenario==0||scenario==3||scenario==7||scenario==9?1u:0u));
  CHECK(machine_reg(cpu,UC_X86_REG_EAX)==0xdeadbeef);
  CHECK(machine_reg(cpu,UC_X86_REG_EBX)==0xbad123);
  CHECK(machine_reg(cpu,UC_X86_REG_EDX)==0xabcdef);
  CHECK(machine_reg(cpu,UC_X86_REG_EFLAGS)==0x203);
  CHECK(machine_word(cpu,CLIENT+0x1c)==0x9999);
  UC(uc_close(cpu));
 }
 for(unsigned scenario=0;scenario<9;++scenario) {
  uc_engine *cpu=machine_open(UC_MODE_32,0x100000);
  UC(uc_mem_write(cpu,0x10000,blob.data,blob.size));
  fixture f={0};f.scenario=scenario;f.vm=VM;
  machine_put(cpu,VM+8,CLIENT);
  uc_hook hook;UC(uc_hook_add(cpu,&hook,UC_HOOK_INTR,(void *)(uintptr_t)initialization,&f,1,0));
  machine_set(cpu,UC_X86_REG_EBP,CLIENT);
  machine_set(cpu,UC_X86_REG_EFLAGS,0x202);
  machine_call32(cpu,symbols[4]);
  CHECK(f.query==3&&machine_get(cpu,symbols[7])==0x33441122);
  CHECK(f.nested==0&&f.enabled==(scenario==0?1u:0u));
  CHECK(machine_get(cpu,symbols[5])==(scenario==0?1u:0u));
  CHECK((machine_reg(cpu,UC_X86_REG_EFLAGS)&1)==(scenario>=1&&scenario<=5?1u:0u));
  CHECK(f.destroyed==(scenario>=3&&scenario<=5?1u:0u));
  CHECK(f.live_hooks==(scenario==0||scenario==6?2u:scenario>=7?1u:0u));
  UC(uc_close(cpu));
 }
 puts("PASS LFNCMP95 JFT exit token, VM identity, predecessor and client restoration");
}
