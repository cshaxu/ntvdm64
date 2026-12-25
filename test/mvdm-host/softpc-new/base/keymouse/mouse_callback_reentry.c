/* Callback bodies exercised with controlled registers and stack. */
#include <stdlib.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint16_t word; typedef word MOUSE_CALL_MASK;
typedef uint16_t IU16;
#define LOCAL static
#define IFN0() (void)
#define IFN1(a,b) (a b)
#define IFN3(a,b,c,d,e,f) (a b,c d,e f)
#define NTVDM 1
#define CPU_40_STYLE 1
#include "bop-adjust.inc"
#define MOUSE_VERBOSE 0
#define note_trace0(a,b) ((void)0)
#define MOUSE_INT2_SEGMENT 0xf000
#define MOUSE_INT2_OFFSET 0x100
#define MOUSE_CALL_MASK_POSITION_BIT 1
#define MOUSE_CURSOR_DISPLAYED 1
static word mvdm_host_keymouse_test_reg[12]; enum { AX,BX,CX,DX,SI,DI,ES,BP,DS,SS,SP,CS };
#define REG(n) static word get##n(void){return mvdm_host_keymouse_test_reg[n];} static void set##n(word v){mvdm_host_keymouse_test_reg[n]=v;}
REG(AX) REG(BX) REG(CX) REG(DX) REG(SI) REG(DI) REG(ES) REG(BP) REG(DS) REG(SP)
static word getSS(void){return mvdm_host_keymouse_test_reg[SS];} static void setCS(word v){mvdm_host_keymouse_test_reg[CS]=v;}
static word mvdm_host_keymouse_test_ip;
static void setIP(word v){mvdm_host_keymouse_test_ip=v;} static void setIF(word v){(void)v;}
static unsigned char mvdm_host_keymouse_test_mem[65536];
static unsigned effective_addr(word seg,word off){(void)seg;return off;}
static void sas_storew(unsigned a,word v){mvdm_host_keymouse_test_mem[a]=v;mvdm_host_keymouse_test_mem[(a+1)&65535]=v>>8;}
static void sas_loadw(unsigned a,word *v){*v=(word)(mvdm_host_keymouse_test_mem[a]|mvdm_host_keymouse_test_mem[(a+1)&65535]<<8);}
static struct { struct {word x,y;} position; word button_status;} cursor_status;
static struct {word x,y;} mouse_motion;
static int cursor_flag,mvdm_host_keymouse_test_draws,mvdm_host_keymouse_test_flushes,mvdm_host_keymouse_test_resumes;
static word saved_AX,saved_BX,saved_CX,saved_DX,saved_SI,saved_DI,saved_ES,saved_BP,saved_DS,last_condition_mask;
static void cursor_display(void){mvdm_host_keymouse_test_draws++;} static void host_flush_screen(void){mvdm_host_keymouse_test_flushes++;}
static void ResumeMouseInterrupts(void){mvdm_host_keymouse_test_resumes++;}

#include "mouse-callback-return.inc"
#include "mouse-callback-enter.inc"

static void mvdm_host_keymouse_test_die(const char *msg){puts(msg);exit(1);}
#include <stdlib.h>
static void mvdm_host_keymouse_test_verify(const word *expected,const char *where){
 int i; for(i=AX;i<=DS;i++)if(mvdm_host_keymouse_test_reg[i]!=expected[i]){printf("%s: reg %d expected %04x got %04x\n",where,i,expected[i],mvdm_host_keymouse_test_reg[i]);exit(1);}
}
static void mvdm_host_keymouse_test_retf(void){
 word off,seg;
 sas_loadw(mvdm_host_keymouse_test_reg[SP],&off);
 sas_loadw((word)(mvdm_host_keymouse_test_reg[SP]+2),&seg);
 if(off!=MOUSE_INT2_OFFSET||seg!=MOUSE_INT2_SEGMENT)mvdm_host_keymouse_test_die("callback return address");
 mvdm_host_keymouse_test_reg[SP]+=4;
}
static void mvdm_host_keymouse_test_verify_reset_targets(void) {
 enum { BIOS_VAR_SEGMENT = 0x40, IO_ROM_INIT = 0x67, IO_ROM_SEG = 0x69 };
 word temp_word = 0, user_stack = 0x200;
 sas_storew(user_stack + 2, 1);
 sas_storew(user_stack + 4, 0x1234);
#include "bop-block.inc"
 if (mvdm_host_keymouse_test_ip != 1 || mvdm_host_keymouse_test_reg[CS] != 0x1234) mvdm_host_keymouse_test_die("block move return");
 sas_storew(IO_ROM_INIT, 0xffff);
 sas_storew(IO_ROM_SEG, 0x5678);
#include "bop-jump.inc"
 if (mvdm_host_keymouse_test_ip != 0xffff || mvdm_host_keymouse_test_reg[CS] != 0x5678) mvdm_host_keymouse_test_die("far reset jump");
 puts("PASS: BIOS block move and far jump preserve exact continuation IP");
}
void verify_mouse_consume(void);
int main(void){
 word outer[9],inner[9]; int i; memset(mvdm_host_keymouse_test_mem,0,sizeof(mvdm_host_keymouse_test_mem));
word frame_size;
 mvdm_host_keymouse_test_verify_reset_targets();
 for(i=AX;i<=DS;i++)mvdm_host_keymouse_test_reg[i]=(word)(0x1100+i*0x111); mvdm_host_keymouse_test_reg[SI]=0x1f8f;mvdm_host_keymouse_test_reg[BP]=0x8f90;mvdm_host_keymouse_test_reg[SS]=0x3456;mvdm_host_keymouse_test_reg[SP]=0x1000;
 memcpy(outer,mvdm_host_keymouse_test_reg,sizeof outer);cursor_flag=MOUSE_CURSOR_DISPLAYED;
 mouse_motion.x=0x780;mouse_motion.y=1080;cursor_status.position.x=639;cursor_status.position.y=479;
 jump_to_user_subroutine(1,0x1234,0x4321);
 frame_size=(word)(0x1000-mvdm_host_keymouse_test_reg[SP]);
 if(frame_size!=24)mvdm_host_keymouse_test_die("callback stack contract");
 if(mvdm_host_keymouse_test_ip!=0x4321)mvdm_host_keymouse_test_die("callback entry offset");
 if(mvdm_host_keymouse_test_reg[CS]!=0x1234)mvdm_host_keymouse_test_die("outer frame placement");
 memcpy(inner,mvdm_host_keymouse_test_reg,sizeof inner);jump_to_user_subroutine(0,0x5678,0x8765);
 if(mvdm_host_keymouse_test_ip!=0x8765||mvdm_host_keymouse_test_reg[CS]!=0x5678)mvdm_host_keymouse_test_die("nested entry");
 if(mvdm_host_keymouse_test_reg[SP]!=(word)(0x1000-2*frame_size))mvdm_host_keymouse_test_die("nested frame placement");
 for(i=AX;i<=DS;i++)mvdm_host_keymouse_test_reg[i]=(word)(0xa000+i);
 mvdm_host_keymouse_test_retf();mouse_int2();mvdm_host_keymouse_test_verify(inner,"inner");if(mvdm_host_keymouse_test_reg[SP]!=(word)(0x1000-frame_size))mvdm_host_keymouse_test_die("inner stack");
 mvdm_host_keymouse_test_retf();mouse_int2();mvdm_host_keymouse_test_verify(outer,"outer");
 if(mvdm_host_keymouse_test_reg[SP]!=0x1000||mvdm_host_keymouse_test_draws!=1||mvdm_host_keymouse_test_flushes!=2||mvdm_host_keymouse_test_resumes!=2)mvdm_host_keymouse_test_die("return effects");
 /* A normal callback and 16-bit stack wrapping retain the same contract. */
 mvdm_host_keymouse_test_reg[SP]=8;memcpy(outer,mvdm_host_keymouse_test_reg,sizeof outer);jump_to_user_subroutine(0,0x1234,0x4321);
 if(mvdm_host_keymouse_test_reg[SP]!=(word)(8-frame_size))mvdm_host_keymouse_test_die("wrapped frame placement");
 mvdm_host_keymouse_test_retf();mouse_int2();mvdm_host_keymouse_test_verify(outer,"wrapped single");
 if(mvdm_host_keymouse_test_reg[SP]!=8||mvdm_host_keymouse_test_draws!=1||mvdm_host_keymouse_test_flushes!=3||mvdm_host_keymouse_test_resumes!=3)mvdm_host_keymouse_test_die("wrapped return effects");
 mvdm_host_keymouse_test_reg[SP]=0x2000;
 jump_to_user_subroutine(0,0x1234,0x4321);
 jump_to_user_subroutine(1,0x1234,0x4321);
 mvdm_host_keymouse_test_retf();mouse_int2();
 if(mvdm_host_keymouse_test_draws!=2)mvdm_host_keymouse_test_die("inner motion");
 mvdm_host_keymouse_test_retf();mouse_int2();mvdm_host_keymouse_test_verify(outer,"outer idle");
 if(mvdm_host_keymouse_test_draws!=2||mvdm_host_keymouse_test_reg[SP]!=0x2000)mvdm_host_keymouse_test_die("outer idle mask");
 verify_mouse_consume();
 puts("PASS: original callback bodies preserve independent nested guest frames");return 0;
}
