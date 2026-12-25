/* Actual original XMS block provider and suballocator; register/callback seams only. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "suballoc.h"
#define MVDM_HOST_XMS_486_TEST_BASE 0x110000u
#define MVDM_HOST_XMS_486_TEST_SIZE 0x10000u
PVOID ExtMemSA;
UINT VdmExitCode;
static uint16_t mvdm_host_xms_486_test_ax,mvdm_host_xms_486_test_bx,mvdm_host_xms_486_test_cx,mvdm_host_xms_486_test_dx;
static unsigned mvdm_host_xms_486_test_checks, mvdm_host_xms_486_test_failures, mvdm_host_xms_486_test_commits, mvdm_host_xms_486_test_decommits, mvdm_host_xms_486_test_moves;
static unsigned char mvdm_host_xms_486_test_bytes[MVDM_HOST_XMS_486_TEST_SIZE];
USHORT getAX(void){return mvdm_host_xms_486_test_ax;} USHORT getBX(void){return mvdm_host_xms_486_test_bx;} USHORT getDX(void){return mvdm_host_xms_486_test_dx;}
void setAX(USHORT v){mvdm_host_xms_486_test_ax=v;} void setCX(USHORT v){mvdm_host_xms_486_test_cx=v;}
void fixture_unexpected(void){fprintf(stderr,"Unexpected out-of-scope XMS move/query entry\n");abort();}
void xmsAllocBlock(void); void xmsReallocBlock(void); void xmsFreeBlock(void);
#define MVDM_HOST_XMS_486_TEST_CHECK(x) do {++mvdm_host_xms_486_test_checks;if(!(x)){++mvdm_host_xms_486_test_failures;printf("FAIL line %d: %s\n",__LINE__,#x);}}while(0)
static NTSTATUS mvdm_host_xms_486_test_commit(ULONG a,ULONG n){MVDM_HOST_XMS_486_TEST_CHECK(a>=MVDM_HOST_XMS_486_TEST_BASE && n<=MVDM_HOST_XMS_486_TEST_SIZE && a-MVDM_HOST_XMS_486_TEST_BASE<=MVDM_HOST_XMS_486_TEST_SIZE-n);++mvdm_host_xms_486_test_commits;return 0;}
static NTSTATUS mvdm_host_xms_486_test_decommit(ULONG a,ULONG n){MVDM_HOST_XMS_486_TEST_CHECK(a>=MVDM_HOST_XMS_486_TEST_BASE && n<=MVDM_HOST_XMS_486_TEST_SIZE && a-MVDM_HOST_XMS_486_TEST_BASE<=MVDM_HOST_XMS_486_TEST_SIZE-n);++mvdm_host_xms_486_test_decommits;return 0;}
static void mvdm_host_xms_486_test_move(ULONG d,ULONG s,ULONG n){MVDM_HOST_XMS_486_TEST_CHECK(d>=MVDM_HOST_XMS_486_TEST_BASE && s>=MVDM_HOST_XMS_486_TEST_BASE && n<=MVDM_HOST_XMS_486_TEST_SIZE && d-MVDM_HOST_XMS_486_TEST_BASE<=MVDM_HOST_XMS_486_TEST_SIZE-n && s-MVDM_HOST_XMS_486_TEST_BASE<=MVDM_HOST_XMS_486_TEST_SIZE-n);++mvdm_host_xms_486_test_moves;memmove(mvdm_host_xms_486_test_bytes+d-MVDM_HOST_XMS_486_TEST_BASE,mvdm_host_xms_486_test_bytes+s-MVDM_HOST_XMS_486_TEST_BASE,n);}
static ULONG mvdm_host_xms_486_test_freebytes(void){ULONG f,l;MVDM_HOST_XMS_486_TEST_CHECK(SAQueryFree(ExtMemSA,&f,&l));return f;}
int main(void){
 unsigned i;USHORT block,grown;ULONG initial;
 ExtMemSA=SAInitialize(MVDM_HOST_XMS_486_TEST_BASE,MVDM_HOST_XMS_486_TEST_SIZE,mvdm_host_xms_486_test_commit,mvdm_host_xms_486_test_decommit,mvdm_host_xms_486_test_move);MVDM_HOST_XMS_486_TEST_CHECK(ExtMemSA!=NULL);initial=mvdm_host_xms_486_test_freebytes();MVDM_HOST_XMS_486_TEST_CHECK(initial==MVDM_HOST_XMS_486_TEST_SIZE);
 for(i=0;i<2;++i){mvdm_host_xms_486_test_dx=0;mvdm_host_xms_486_test_ax=0xdead;xmsAllocBlock();MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_ax==MVDM_HOST_XMS_486_TEST_BASE/1024);MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_freebytes()==initial);}
 MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_commits==0 && mvdm_host_xms_486_test_decommits==0 && mvdm_host_xms_486_test_moves==0);
 mvdm_host_xms_486_test_dx=8;xmsAllocBlock();block=mvdm_host_xms_486_test_ax;MVDM_HOST_XMS_486_TEST_CHECK(block==MVDM_HOST_XMS_486_TEST_BASE/1024);memset(mvdm_host_xms_486_test_bytes,0x5a,8192);MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_freebytes()==initial-8192);
 /* HIMEM normally handles equal sizes before the BOP. Exercise the XP host entry directly. */
 mvdm_host_xms_486_test_ax=block;mvdm_host_xms_486_test_dx=8;mvdm_host_xms_486_test_bx=8;mvdm_host_xms_486_test_cx=0;xmsReallocBlock();
 MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_cx==block);MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_freebytes()==initial-8192);
 mvdm_host_xms_486_test_dx=0;xmsAllocBlock();MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_ax==MVDM_HOST_XMS_486_TEST_BASE/1024);MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_freebytes()==initial-8192);
 mvdm_host_xms_486_test_ax=MVDM_HOST_XMS_486_TEST_BASE/1024;mvdm_host_xms_486_test_dx=0;mvdm_host_xms_486_test_bx=1;xmsReallocBlock();grown=mvdm_host_xms_486_test_cx;MVDM_HOST_XMS_486_TEST_CHECK(grown!=0 && grown!=block);MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_freebytes()==initial-9216);MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_bytes[0]==0x5a && mvdm_host_xms_486_test_bytes[8191]==0x5a);
 mvdm_host_xms_486_test_ax=grown;mvdm_host_xms_486_test_dx=1;xmsFreeBlock();MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_ax==1);mvdm_host_xms_486_test_ax=block;mvdm_host_xms_486_test_dx=8;xmsFreeBlock();MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_ax==1);MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_freebytes()==initial);
 mvdm_host_xms_486_test_dx=0xffff;xmsAllocBlock();MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_ax==0);MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_freebytes()==initial);
 mvdm_host_xms_486_test_dx=4;xmsAllocBlock();block=mvdm_host_xms_486_test_ax;MVDM_HOST_XMS_486_TEST_CHECK(block!=0);memset(mvdm_host_xms_486_test_bytes+(ULONG)block*1024-MVDM_HOST_XMS_486_TEST_BASE,0x3c,4096);
 mvdm_host_xms_486_test_ax=block;mvdm_host_xms_486_test_dx=4;mvdm_host_xms_486_test_bx=8;xmsReallocBlock();grown=mvdm_host_xms_486_test_cx;MVDM_HOST_XMS_486_TEST_CHECK(grown!=0);MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_bytes[(ULONG)grown*1024-MVDM_HOST_XMS_486_TEST_BASE]==0x3c);MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_bytes[(ULONG)grown*1024-MVDM_HOST_XMS_486_TEST_BASE+4095]==0x3c);
 mvdm_host_xms_486_test_ax=grown;mvdm_host_xms_486_test_dx=8;xmsFreeBlock();MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_ax==1);MVDM_HOST_XMS_486_TEST_CHECK(mvdm_host_xms_486_test_freebytes()==initial);
 printf("XMS boundary assertions=%u failures=%u\n",mvdm_host_xms_486_test_checks,mvdm_host_xms_486_test_failures);return mvdm_host_xms_486_test_failures?1:0;
}
