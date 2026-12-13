#include "machine.h"
enum { BASE = 0x20000 };
typedef struct { unsigned fault, country, cp, sets, exited, result; } state;
static void interrupt(uc_engine *cpu, uint32_t vector, void *opaque)
{
    state *s = opaque;
    unsigned ax = machine_reg(cpu, UC_X86_REG_AX), bx = machine_reg(cpu, UC_X86_REG_BX);
    unsigned flags = machine_reg(cpu, UC_X86_REG_EFLAGS) & ~1u;
    if (vector == 0x2f) {
        CHECK(ax == 0x1400); machine_set(cpu, UC_X86_REG_AX, s->fault == 1 ? 0 : 0xff);
    } else {
        CHECK(vector == 0x21);
        if (ax == 0x38ff) {
            CHECK(machine_reg(cpu, UC_X86_REG_DX) == 0xffff); ++s->sets;
            s->country = bx; if(s->fault == 3) flags |= 1;
        } else if (ax == 0x6602) {
            CHECK(s->sets == 1); ++s->sets; s->cp = bx; if(s->fault == 4) flags |= 1;
        } else if (ax == 0x3800) { CHECK(s->sets == 2); machine_set(cpu, UC_X86_REG_BX, s->country + (s->fault == 5)); if(s->fault == 2) flags |= 1; }
        else if (ax == 0x6601) { machine_set(cpu, UC_X86_REG_BX, s->cp + (s->fault == 6)); if(s->fault == 7) flags |= 1; }
        else if ((ax >> 8) == 0x4c) { s->exited=1; s->result=ax & 255; UC(uc_emu_stop(cpu)); }
        else CHECK((ax >> 8) == 9);
    }
    machine_set(cpu, UC_X86_REG_EFLAGS, flags);
}
static void check(machine_bytes payload,const char *args,unsigned fault,unsigned result)
{
    uc_engine *cpu=machine_open(UC_MODE_16,0x100000);uc_hook hook;state s={0};s.fault=fault;
    uint8_t length=(uint8_t)strlen(args);CHECK(payload.size<0xff00 && length<127);
    UC(uc_mem_write(cpu,BASE+0x100,payload.data,payload.size));
    UC(uc_mem_write(cpu,BASE+0x80,&length,1));UC(uc_mem_write(cpu,BASE+0x81,args,length));
    machine_set(cpu,UC_X86_REG_CS,BASE>>4);machine_set(cpu,UC_X86_REG_DS,BASE>>4);
    machine_set(cpu,UC_X86_REG_ES,BASE>>4);machine_set(cpu,UC_X86_REG_SS,BASE>>4);
    machine_set(cpu,UC_X86_REG_SP,0xfffe);
    UC(uc_hook_add(cpu,&hook,UC_HOOK_INTR,(void *)(uintptr_t)interrupt,&s,1,0));
    UC(uc_emu_start(cpu,BASE+0x100,BASE+0x10000,1000000,100000));
    CHECK(s.exited && s.result==result); if(result==64) CHECK(!s.sets); UC(uc_close(cpu));
}
void run_nlsset(machine_bytes payload)
{
    check(payload,"86 936",0,0);
    check(payload," 49\t850 ",0,0);
    check(payload,"65535 65535",0,0);
    const char *bad[]={"","86","0 936","86 0","65536 936","86 999999","-1 936","86 93x",
        "86 936 WIN.COM","86 936 INIT.EXE WIN.COM","86 936 1"};
    for(unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);++i)check(payload,bad[i],0,64);
    for(unsigned fault=1;fault<=7;++fault)check(payload,"86 936",fault,1);
    puts("PASS NLSSET two arguments, provider failures and readback");
}
