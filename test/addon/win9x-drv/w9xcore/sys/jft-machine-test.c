#include "machine.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unicorn/unicorn.h>
#include <unicorn/x86.h>
static uc_engine *u;
static uint16_t sym[15];
static void put(unsigned a,const void *p,size_t n){UC(uc_mem_write(u,a,p,n));}
static void get(unsigned a,void *p,size_t n){UC(uc_mem_read(u,a,p,n));}
static uint16_t word(unsigned a){uint16_t v;get(a,&v,2);return v;}
static uint32_t dword(unsigned a){uint32_t v;get(a,&v,4);return v;}
static void reg(int r,uint32_t v){UC(uc_reg_write(u,r,&v));}
static uint32_t rv(int r){uint32_t v=0;UC(uc_reg_read(u,r,&v));return v;}
static void psp(uint16_t p){unsigned a=(unsigned)p*16;uint8_t b[256]={0};uint32_t pointer=((uint32_t)p<<16)|0x18;uint16_t n=20;memset(b+24,255,20);for(unsigned i=0;i<5;i++)b[24+i]=(uint8_t)i;memcpy(b+0x32,&n,2);memcpy(b+0x34,&pointer,4);put(a,b,sizeof(b));}
static unsigned ptr(uint16_t p){uint32_t v=dword((unsigned)p*16+0x34);return (v>>16)*16+(v&65535);}
static uint32_t call(unsigned entry,uint16_t p,uint16_t n,uint16_t offset,uint32_t generation){uint16_t ret=0xfff0;reg(UC_X86_REG_CS,0x2000);reg(UC_X86_REG_SS,0x6000);reg(UC_X86_REG_SP,0x8000);reg(UC_X86_REG_DS,0x1234);reg(UC_X86_REG_ES,0x2345);reg(UC_X86_REG_FS,0x3456);reg(UC_X86_REG_BX,p);reg(UC_X86_REG_CX,n);reg(UC_X86_REG_SI,offset);reg(UC_X86_REG_EDX,generation);reg(UC_X86_REG_EFLAGS,0x602);put(0x68000,&ret,2);UC(uc_emu_start(u,0x20000+entry,0x2fff0,1000000,100000));CHECK(rv(UC_X86_REG_SP)==0x8002);CHECK(rv(UC_X86_REG_DS)==0x1234);CHECK(rv(UC_X86_REG_ES)==0x2345);CHECK(rv(UC_X86_REG_FS)==0x3456);CHECK(rv(UC_X86_REG_BX)==p);CHECK(rv(UC_X86_REG_CX)==n);CHECK(rv(UC_X86_REG_SI)==offset);CHECK(rv(UC_X86_REG_EDX)==generation);CHECK((rv(UC_X86_REG_EFLAGS)&0x600)==0x600);CHECK(!!rv(UC_X86_REG_AX)==!!(rv(UC_X86_REG_EFLAGS)&1));return rv(UC_X86_REG_AX);}
static void empty(unsigned a,unsigned n){uint8_t b[4096];CHECK(n<=sizeof(b));memset(b,255,n);put(a,b,n);}
static unsigned release_error,release_calls;
static void release_dos(uc_engine *engine,uint32_t vector,void *opaque){
 uint16_t zero=0;(void)engine;(void)opaque;CHECK(vector==0xf1);
 CHECK(rv(UC_X86_REG_AX)==0x4000);CHECK(ptr(0x3000)==0x40000);
 CHECK(word(0x30032)==32);CHECK(word(0x3fff1)==0x3000);
 release_calls++;if(!release_error)put(0x3fff1,&zero,2);
 reg(UC_X86_REG_AX,release_error);
 reg(UC_X86_REG_EFLAGS,(rv(UC_X86_REG_EFLAGS)&~1u)|(release_error!=0));
}
static void dos_table(void){
 uint16_t n=32,owner=0x3000,paragraphs=2;uint32_t p=0x40000000;
 uint8_t signature='M',handles[32];psp(0x3000);memset(handles,255,sizeof(handles));
 for(unsigned i=0;i<30;i++)handles[i]=(uint8_t)i;
 put(0x30032,&n,2);put(0x30034,&p,4);put(0x3fff0,&signature,1);
 put(0x3fff1,&owner,2);put(0x3fff3,&paragraphs,2);put(0x40000,handles,sizeof(handles));
}
#define JFT_CONTROL sym[6]
#define JFT_INT21 sym[7]
#define JFT_ENSURE_OPEN sym[8]
#define JFT_MULTIPLEX sym[9]
#define RESIZE_ERROR sym[10]
#define RESIZE_CALLS sym[11]
static unsigned interrupt_call(unsigned entry,unsigned ax,unsigned bx,unsigned cx,unsigned dx){uint16_t frame[3]={0xfff0,0x2000,0x603};reg(UC_X86_REG_CS,0x2000);reg(UC_X86_REG_SS,0x6000);reg(UC_X86_REG_SP,0x8000);reg(UC_X86_REG_DS,0x1234);reg(UC_X86_REG_ES,0x2345);reg(UC_X86_REG_FS,0x3456);reg(UC_X86_REG_AX,ax);reg(UC_X86_REG_BX,bx);reg(UC_X86_REG_CX,cx);reg(UC_X86_REG_EDX,dx);reg(UC_X86_REG_EFLAGS,0x202);put(0x68000,frame,6);UC(uc_emu_start(u,0x20000+entry,0x2fff0,1000000,100000));CHECK(rv(UC_X86_REG_SP)==0x8006);CHECK(rv(UC_X86_REG_DS)==0x1234);CHECK(rv(UC_X86_REG_ES)==0x2345);CHECK((rv(UC_X86_REG_EFLAGS)&0x600)==0x600);return rv(UC_X86_REG_AX);}

static void sft_read(uc_engine *engine,uc_mem_type type,uint64_t address,int size,int64_t value,void *user)
{
    (void)engine; (void)size; (void)value;
    CHECK(type==UC_MEM_READ);
    *(unsigned *)user |= 1u << (address >> 12);
}

static void check_sft_pages(void)
{
    uint16_t lists[]={0x20,0x500}, first[]={0,0x600}, head[]={0,0x7f3,5}, tail[]={0xffff,0,123};
    uc_hook hook;
    unsigned pages=0;
    put(0x20000+sym[13],lists,2);
    put(0x20000+sym[14],lists+1,2);
    put(0x5024,first,sizeof first);
    put(0x6000,head,sizeof head);
    put(0x7f30,tail,sizeof tail);
    UC(uc_hook_add(u,&hook,UC_HOOK_MEM_READ|UC_HOOK_MEM_WRITE,(void *)(uintptr_t)sft_read,&pages,0x6000,0x8fff));
    CHECK(call(sym[12],0x3000,0,0,0)==0);
    CHECK(pages==0x1c0); /* tables on pages 6 and 7, last entries on page 8 */
    put(0x7f30,first,sizeof first); /* cyclic chain */
    CHECK(call(sym[12],0x3000,0,0,0)==4);
    UC(uc_hook_del(u,hook));
    tail[2]=250; /* five entries in head, last valid index FEh */
    put(0x7f30,tail,sizeof tail);
    CHECK(call(sym[12],0x3000,0,0,0)==0);
    tail[2]=251;
    put(0x7f30,tail,sizeof tail);
    CHECK(call(sym[12],0x3000,0,0,0)==4);
    tail[2]=0;
    put(0x7f30,tail,sizeof tail);
    CHECK(call(sym[12],0x3000,0,0,0)==4);
    first[0]=0xffe0; /* header fits, one 33-byte record wraps */
    put(0x5024,first,sizeof first);
    tail[2]=1;
    put(0x15fe0,tail,sizeof tail);
    CHECK(call(sym[12],0x3000,0,0,0)==4);
    first[0]=0xfffb; /* even the six-byte header would wrap */
    put(0x5024,first,sizeof first);
    CHECK(call(sym[12],0x3000,0,0,0)==4);
}

static void check_table_identity(unsigned table)
{
    const uint32_t saved = dword(0x30034);
    const uint16_t offsets[] = {0, 15, sym[2], (uint16_t)(saved + 1), sym[3], 0xffff};
    const uint32_t generation = dword(table - 12);
    for (unsigned i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
        uint32_t candidate = 0x20000000u | offsets[i];
        put(0x30034, &candidate, sizeof(candidate));
        CHECK(call(sym[0], 0x3000, 24, 0, 0) == 8);
        CHECK(dword(0x30034) == candidate && word(0x30032) == 36);
        CHECK(dword(table - 12) == generation && word(table - 8) == 36);
    }
    put(0x30034, &saved, sizeof(saved));
    for (unsigned i = 24; i < 36; ++i) {
        uint8_t live = 7;
        put(table + i, &live, 1);
        CHECK(call(sym[0], 0x3000, 24, 0, 0) == 4);
        CHECK(ptr(0x3000) == table && word(0x30032) == 36);
        empty(table + i, 1);
    }
}

void run_jft(machine_bytes payload)
{
unsigned a,old,token;uint32_t g,oldg;uint16_t off;
memcpy(sym,payload.data+payload.size-sizeof(sym),sizeof(sym));u=machine_open(UC_MODE_16,0x200000);put(0x20000,payload.data,payload.size);
 check_sft_pages();
 psp(0x3000);CHECK(call(sym[0],0x3000,36,0,0)==0);a=ptr(0x3000);CHECK(word(0x30032)==36);CHECK(a>=0x20000u+sym[2]+16&&a<0x20000u+sym[3]);for(unsigned i=0;i<36;i++){uint8_t v;get(a+i,&v,1);CHECK(v==(i<5?i:255));}g=dword(a-12);CHECK(g==1);
 check_table_identity(a);
 {uint8_t v=7;put(a+30,&v,1);}CHECK(call(sym[0],0x3000,20,0,0)==4);CHECK(ptr(0x3000)==a&&word(0x30032)==36);empty(a+30,1);CHECK(call(sym[0],0x3000,24,0,0)==0);CHECK(ptr(0x3000)==a&&word(0x30032)==24);CHECK(call(sym[0],0x3000,32,0,0)==0);CHECK(ptr(0x3000)==a);CHECK(call(sym[0],0x3000,20,0,0)==0);CHECK(ptr(0x3000)==0x30018);CHECK(word(0x20000u+sym[2])==4096);
 oldg=g;for(unsigned i=0;i<40;i++){psp(0x3000);CHECK(call(sym[0],0x3000,128,0,0)==0);a=ptr(0x3000);g=dword(a-12);CHECK(g>oldg);off=(uint16_t)(a-0x20000);CHECK(call(sym[1],0x3000,0,off,g)==6);empty(a,128);CHECK(call(sym[1],0x3000,0,off,oldg)==6);CHECK(call(sym[1],0x3000,0,off,g)==0);CHECK(call(sym[1],0x3000,0,off,g)==6);oldg=g;}CHECK(word(0x20000u+sym[2])==4096);
 psp(0x3000);psp(0x3100);CHECK(call(sym[0],0x3000,128,0,0)==0);old=ptr(0x3000);token=dword(old-12);CHECK(call(sym[0],0x3100,128,0,0)==0);CHECK(call(sym[0],0x3000,512,0,0)==0);a=ptr(0x3000);CHECK(a!=old);CHECK(call(sym[1],0x3000,0,(uint16_t)(old-0x20000),token)==6);CHECK(call(sym[0],0x3000,65535,0,0)==1);CHECK(call(sym[0],0x3000,4096,0,0)==8);CHECK(ptr(0x3000)==a&&word(0x30032)==512);
 empty(a,512);CHECK(call(sym[1],0x3000,0,(uint16_t)(a-0x20000),dword(a-12))==0);a=ptr(0x3100);empty(a,128);CHECK(call(sym[1],0x3100,0,(uint16_t)(a-0x20000),dword(a-12))==0);CHECK(word(0x20000u+sym[2])==4096);
 {uc_hook hook;UC(uc_hook_add(u,&hook,UC_HOOK_INTR,(void *)(uintptr_t)release_dos,0,1,0));
 dos_table();release_error=9;CHECK(call(sym[0],0x3000,48,0,0)==9);
 CHECK(release_calls==1&&ptr(0x3000)==0x40000&&word(0x30032)==32);
 CHECK(word(0x20000u+sym[2])==4096&&word(0x20000u+sym[2]+2)==0);
 CHECK(word(0x3fff1)==0x3000);
 release_error=0;CHECK(call(sym[0],0x3000,48,0,0)==0);a=ptr(0x3000);
 CHECK(release_calls==2&&word(0x3fff1)==0&&word(0x30032)==48);
 for(unsigned i=0;i<48;i++){uint8_t v;get(a+i,&v,1);CHECK(v==(i<30?i:255));}
 empty(a,48);CHECK(call(sym[1],0x3000,0,(uint16_t)(a-0x20000),dword(a-12))==0);
 for(unsigned i=0;i<4;i++){uint16_t v;dos_table();
 if(i==0){v=0x3100;put(0x3fff1,&v,2);} /* Different owner. */
 if(i==1){v=1;put(0x3fff3,&v,2);} /* Too small for current table. */
 if(i==2){v=1;put(0x30034,&v,2);} /* Not a DOS AH67 layout. */
 if(i==3){v=0;put(0x3fff0,&v,1);} /* Invalid MCB signature. */
 CHECK(call(sym[0],0x3000,48,0,0)==8);CHECK(release_calls==2);
 CHECK(word(0x30032)==32&&word(0x20000u+sym[2]+2)==0);}
 dos_table();CHECK(call(sym[0],0x3000,4096,0,0)==8);CHECK(release_calls==2&&ptr(0x3000)==0x40000);
 UC(uc_hook_del(u,hook));}
 psp(0x3000);{uint32_t v=0xffffffff;put(0x20000u+sym[4],&v,4);}CHECK(call(sym[0],0x3000,128,0,0)==8);CHECK(ptr(0x3000)==0x30018);CHECK(word(0x20000u+sym[2]+2)==0);

UC(uc_close(u));
memcpy(sym,payload.data+payload.size-sizeof(sym),sizeof(sym));u=machine_open(UC_MODE_16,0x200000);put(0x20000,payload.data,payload.size);
release_calls=0;psp(0x3000);
CHECK(interrupt_call(JFT_CONTROL,0,0,0,0)==6);CHECK(rv(UC_X86_REG_EFLAGS)&1);CHECK(interrupt_call(JFT_INT21,0x6700,128,0,0)==0xface);CHECK(ptr(0x3000)==0x30018);
CHECK(call(sym[0],0x3000,128,0,0)==0);a=ptr(0x3000);CHECK(interrupt_call(JFT_CONTROL,0,0,0,0)==0);CHECK(!(rv(UC_X86_REG_EFLAGS)&1));CHECK(rv(UC_X86_REG_BX)==0x3000);off=(uint16_t)rv(UC_X86_REG_CX);token=rv(UC_X86_REG_EDX);CHECK(off==a-0x20000&&token==dword(a-12));
CHECK(interrupt_call(JFT_INT21,0x6700,32,0,0)==0);CHECK(!(rv(UC_X86_REG_EFLAGS)&1));CHECK(word(0x30032)==32);{uint8_t v=7;put(a+30,&v,1);}CHECK(interrupt_call(JFT_INT21,0x6700,20,0,0)==4);CHECK(rv(UC_X86_REG_EFLAGS)&1);CHECK(word(0x30032)==32);
empty(a,32);CHECK(interrupt_call(JFT_CONTROL,1,0x3000,off,token+1)==6);CHECK(rv(UC_X86_REG_EFLAGS)&1);CHECK(interrupt_call(JFT_CONTROL,1,0x3000,off,token)==0);CHECK(!(rv(UC_X86_REG_EFLAGS)&1));CHECK(word(0x20000u+sym[2])==4096);
{const uint16_t requests[]={0x1605,0x1606,0x1606};const uint16_t flags[]={0,1,0};for(unsigned i=0;i<3;i++){CHECK(interrupt_call(JFT_CONTROL,2,0,0,0)==0);CHECK(interrupt_call(JFT_MULTIPLEX,requests[i],0x4321,0x1234,flags[i])==requests[i]);CHECK(rv(UC_X86_REG_BX)==0x4321&&rv(UC_X86_REG_CX)==0x1234&&rv(UC_X86_REG_DX)==flags[i]);CHECK(rv(UC_X86_REG_EFLAGS)==0x603);/* All20 occupied: active entry must grow; disabled entry must not mutate. */psp(0x3000);a=ptr(0x3000);{uint8_t live[20]={0};put(a,live,20);}reg(UC_X86_REG_AX,0);CHECK(call(JFT_ENSURE_OPEN,0x3000,0,0,0)==0);CHECK(word(0x30032)==(i==2?20:36));if(i!=2){a=ptr(0x3000);empty(a,36);CHECK(call(sym[1],0x3000,0,(uint16_t)(a-0x20000),dword(a-12))==0);}}}
{uint16_t error=0;unsigned count=word(0x20000+RESIZE_CALLS);CHECK(interrupt_call(JFT_CONTROL,2,0,0,0)==0);psp(0x3000);{uint8_t live[20]={0};put(ptr(0x3000),live,20);}put(0x20000+RESIZE_ERROR,&error,2);CHECK(call(JFT_ENSURE_OPEN,0x3000,0,0,0x98760000)==0);CHECK(ptr(0x3000)==0x40000&&word(0x30032)==36);CHECK(word(0x20000+RESIZE_CALLS)==count+1);CHECK(word(0x20000u+sym[2]+2)==0);psp(0x3000);{uint8_t live[20]={0};put(ptr(0x3000),live,20);}error=5;put(0x20000+RESIZE_ERROR,&error,2);CHECK(call(JFT_ENSURE_OPEN,0x3000,0,0,0x98760000)==5);CHECK(ptr(0x3000)==0x30018&&word(0x30032)==20);CHECK(word(0x20000u+sym[2]+2)==0);}
{uc_hook hook;UC(uc_hook_add(u,&hook,UC_HOOK_INTR,(void *)(uintptr_t)release_dos,0,1,0));dos_table();release_error=9;CHECK(call(sym[0],0x3000,48,0,0)==9);CHECK(release_calls==1&&ptr(0x3000)==0x40000);release_error=0;CHECK(call(sym[0],0x3000,48,0,0)==0);CHECK(release_calls==2&&word(0x3fff1)==0);a=ptr(0x3000);empty(a,48);CHECK(call(sym[1],0x3000,0,(uint16_t)(a-0x20000),dword(a-12))==0);UC(uc_hook_del(u,hook));}

UC(uc_close(u));
puts("PASS COMPAT95 JFT allocation, DOS migration, rollback, lifecycle tokens and dispatch");
}
