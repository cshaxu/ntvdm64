#include "machine.h"
enum { CONTROL, CLOCK, STATS, ANCHOR, REGISTER, READ, UNREGISTER, BRIDGE, END, COUNT };
typedef struct { uint32_t s[COUNT]; unsigned fail, frees, unregisters, reads, hooks, allocs; } timer_fixture;
static void flag(uc_engine *c, int fail) { machine_set(c,UC_X86_REG_EFLAGS,(machine_reg(c,UC_X86_REG_EFLAGS)&~1u)|(fail?1u:0u)); }
static void interrupt(uc_engine *c,uint32_t n,void *arg)
{
    timer_fixture *f=arg;uint32_t ip=machine_reg(c,UC_X86_REG_EIP),service=machine_get(c,ip),sp=machine_reg(c,UC_X86_REG_ESP);
    CHECK(n==0x20);flag(c,0);
    switch(service) {
    case 0x10076: {
        uint32_t hi=machine_get(c,sp),lo=machine_get(c,sp+4);
        CHECK((hi&0xff00)==0x9a00 && (lo&0xffff)==f->s[END]-f->s[BRIDGE]-1);
        CHECK(((lo>>16)|((hi&255)<<16)|(hi&0xff000000))==f->s[BRIDGE]);
        ++f->allocs;machine_set(c,UC_X86_REG_EAX,f->fail==1?0:0x38);break;
    }
    case 0x10077: CHECK(machine_get(c,sp)==0x38);++f->frees;break;
    case 0x50007: machine_set(c,UC_X86_REG_EAX,3);machine_set(c,UC_X86_REG_EDX,1);break;
    case 0x1011c: flag(c,f->fail==6);break;
    case 0x10090:
        CHECK(machine_reg(c,UC_X86_REG_EAX)==0x50007);CHECK(machine_reg(c,UC_X86_REG_ESI)==f->s[CLOCK]);
        ++f->hooks;machine_set(c,UC_X86_REG_ESI,0x70000);flag(c,f->fail==4);break;
    default: CHECK(0);
    }
    machine_set(c,UC_X86_REG_EIP,ip+4);
}
/* Mock only the external far-call boundary; execute actual initialization/hook code. */
static void instruction(uc_engine *c,uint64_t address,uint32_t size,void *arg)
{
    timer_fixture *f=arg;uint8_t op[2];uint32_t ptr;(void)size;
    UC(uc_mem_read(c,address,op,2));if(op[0]!=0xff||op[1]!=0x1d)return;
    ptr=machine_get(c,address+2);CHECK(machine_word(c,ptr+4)==0x38);flag(c,0);
    if(ptr==f->s[REGISTER]) { machine_set(c,UC_X86_REG_EAX,1);flag(c,f->fail==2); }
    else if(ptr==f->s[READ]) {
        CHECK((machine_reg(c,UC_X86_REG_EAX)&0xffff)==1);
        machine_set(c,UC_X86_REG_EAX,++f->reads==1?3:5);machine_set(c,UC_X86_REG_EDX,0);
        flag(c,f->fail==3 || f->fail==5);
    } else { CHECK(ptr==f->s[UNREGISTER]);++f->unregisters; }
    machine_set(c,UC_X86_REG_EIP,(uint32_t)address+6);
}
void run_tmrcmp(machine_bytes payload)
{
    for(unsigned failure=0;failure<=4;++failure) {
        timer_fixture f={0};uc_hook ih,ch;uc_engine *c=machine_open(UC_MODE_32,0x200000);
        f.fail=failure;memcpy(f.s,machine_slice(payload,payload.size-sizeof(f.s),sizeof(f.s)),sizeof(f.s));
        UC(uc_mem_write(c,0,payload.data,payload.size));
        UC(uc_hook_add(c,&ih,UC_HOOK_INTR,(void *)interrupt,&f,1,0));
        UC(uc_hook_add(c,&ch,UC_HOOK_CODE,(void *)instruction,&f,1,0));
        machine_set(c,UC_X86_REG_EAX,1);machine_call32(c,f.s[CONTROL]);
        CHECK((machine_reg(c,UC_X86_REG_EFLAGS)&1)==(unsigned)(failure!=0));
        CHECK(f.frees==(unsigned)(failure>=2));CHECK(f.unregisters==(unsigned)(failure>=3));
        if(failure) {
            const unsigned frees = f.frees, unregisters = f.unregisters;
            CHECK(machine_get(c,f.s[STATS]+4)==(failure > 3 ? 3 : failure));
            machine_set(c,UC_X86_REG_EAX,5); machine_call32(c,f.s[CONTROL]);
            CHECK(f.frees==frees && f.unregisters==unregisters);
            f.fail=0;
            machine_set(c,UC_X86_REG_EAX,1); machine_call32(c,f.s[CONTROL]);
            CHECK(!(machine_reg(c,UC_X86_REG_EFLAGS)&1) && machine_get(c,f.s[STATS]+4)==4);
            machine_set(c,UC_X86_REG_EAX,5); machine_call32(c,f.s[CONTROL]);
            CHECK(f.frees==frees+1 && f.unregisters==unregisters+1);
        } else {
            CHECK(machine_get(c,f.s[STATS]+4)==4);
            CHECK(machine_get(c,f.s[ANCHOR])==0 && machine_get(c,f.s[ANCHOR]+4)==1);
            machine_set(c,UC_X86_REG_EAX,1);machine_call32(c,f.s[CONTROL]);CHECK(f.allocs==1 && f.hooks==1);
            for(unsigned bad=0;bad<2;++bad) {
                f.fail=bad?5:0;
                machine_set(c,UC_X86_REG_EBX,0x12345678);machine_set(c,UC_X86_REG_ECX,0x87654321);
                machine_set(c,UC_X86_REG_ESI,0x34567890);machine_set(c,UC_X86_REG_EFLAGS,0x603);
                machine_call32(c,f.s[CLOCK]);
                CHECK(machine_reg(c,UC_X86_REG_EAX)==5 && machine_reg(c,UC_X86_REG_EDX)==1);
                CHECK(machine_reg(c,UC_X86_REG_EBX)==0x12345678 && machine_reg(c,UC_X86_REG_ECX)==0x87654321);
                CHECK(machine_reg(c,UC_X86_REG_ESI)==0x34567890 && (machine_reg(c,UC_X86_REG_EFLAGS)&0x601)==0x601);
            }
            CHECK(machine_get(c,f.s[STATS]+8)==2 && machine_get(c,f.s[STATS]+12)==1);
            /* Validate diagnostic buffers before any guest write. */
            machine_put(c,0x60000+12,1);machine_set(c,UC_X86_REG_ESI,0x60000);
            for(unsigned invalid=0;invalid<3;++invalid) {
                machine_put(c,0x60000+24,invalid==0?0:0x61000);
                machine_put(c,0x60000+28,invalid==1?23:24);
                machine_put(c,0x60000+32,invalid==2?0:0x62000);
                machine_set(c,UC_X86_REG_EAX,0x23);machine_call32(c,f.s[CONTROL]);
                CHECK(machine_reg(c,UC_X86_REG_EAX)==87);
            }
            machine_put(c,0x60000+24,0x61000);machine_put(c,0x60000+28,24);machine_put(c,0x60000+32,0x62000);
            machine_set(c,UC_X86_REG_EAX,0x23);machine_call32(c,f.s[CONTROL]);
            CHECK(machine_reg(c,UC_X86_REG_EAX)==0 && machine_get(c,0x62000)==24);
            CHECK(machine_get(c,0x61000)==0x38524d54);
            f.fail=6;machine_set(c,UC_X86_REG_EAX,5);machine_call32(c,f.s[CONTROL]);
            CHECK(f.frees==0 && f.unregisters==0 && machine_get(c,f.s[STATS]+4)==4);
            machine_call32(c,f.s[CLOCK]);
            CHECK(f.frees==0 && f.unregisters==0);
            f.fail=0;machine_set(c,UC_X86_REG_EAX,5);machine_call32(c,f.s[CONTROL]);
            CHECK(f.frees==1 && f.unregisters==1 && machine_get(c,f.s[STATS]+4)==0);
            machine_set(c,UC_X86_REG_EAX,5);machine_call32(c,f.s[CONTROL]);CHECK(f.frees==1);
        }
        UC(uc_close(c));
    }
    puts("PASS TMRCMP98 initialization, rollback, epoch and register preservation");
}
