/* Exact original thunk bodies; controlled provider responses, not layout tests. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef DWORD VPSTR, VPVOID;
#include "wowkbd.h"
typedef void *PVDMFRAME;
#define FASTCALL
static BYTE mvdm_host_wow32_test_state[256], mvdm_host_wow32_test_output[6];
static int mvdm_host_wow32_test_expected_return, mvdm_host_wow32_test_failures, mvdm_host_wow32_test_flush_count;
static ULONG mvdm_host_wow32_test_expected_map;
#define MVDM_HOST_WOW32_TEST_CHECK(c) do {if(!(c)){printf("failure line=%d\n",__LINE__);mvdm_host_wow32_test_failures++;}} while(0)
#define GETARGPTR(frame,size,p) ((p)=(void *)(frame))
#define GETPSZPTR(vp,p) do {MVDM_HOST_WOW32_TEST_CHECK((vp)==1);(p)=(void *)mvdm_host_wow32_test_state;} while(0)
#define GETMISCPTR(vp,p) do {MVDM_HOST_WOW32_TEST_CHECK((vp)==2);(p)=(void *)mvdm_host_wow32_test_output;} while(0)
#define FREEPSZPTR(p) ((void)0)
#define FREEMISCPTR(p) ((void)0)
#define FREEARGPTR(p) ((void)0)
#define FLUSHVDMPTR(vp,cb,p) do {MVDM_HOST_WOW32_TEST_CHECK((vp)==2 && (cb)==4 && (p)==mvdm_host_wow32_test_output);mvdm_host_wow32_test_flush_count++;} while(0)
#define RETURN(v) return (v)
static int mvdm_host_wow32_test_observed_ascii(WORD key, WORD scan, const void *keys, void *out, WORD flags)
{
 MVDM_HOST_WOW32_TEST_CHECK(key==0x41 && scan==0x1e && keys==mvdm_host_wow32_test_state && out==mvdm_host_wow32_test_output && flags==1);
 MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_state[0]==0 && mvdm_host_wow32_test_state[255]==0x80);
 if(mvdm_host_wow32_test_expected_return){mvdm_host_wow32_test_output[0]=0x82;mvdm_host_wow32_test_output[1]=0xa0;}
 return mvdm_host_wow32_test_expected_return;
}
static UINT mvdm_host_wow32_test_observed_map(UINT key, UINT kind)
{MVDM_HOST_WOW32_TEST_CHECK(key==0x41 && kind==2);return mvdm_host_wow32_test_expected_map;}
#undef MapVirtualKey
#define MapVirtualKey mvdm_host_wow32_test_observed_map
#define ToAscii mvdm_host_wow32_test_observed_ascii
#include "selected-keyboard.inc"
int main(void)
{
 TOASCII16 a={1,2,1,0x1e,0x41};
 MAPVIRTUALKEY16 m={2,0x41};
 int i;int returns[]={-1,0,1,2};
 ULONG maps[]={0,0x41,0x80000041};
 mvdm_host_wow32_test_state[255]=0x80;
 MVDM_HOST_WOW32_TEST_CHECK(sizeof(a)==14 && sizeof(m)==4);
 for(i=0;i<4;i++){
  memset(mvdm_host_wow32_test_output,0xa5,sizeof(mvdm_host_wow32_test_output));mvdm_host_wow32_test_expected_return=returns[i];
  MVDM_HOST_WOW32_TEST_CHECK(WKB32ToAscii(&a)==(ULONG)mvdm_host_wow32_test_expected_return);
  MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_output[4]==0xa5 && mvdm_host_wow32_test_output[5]==0xa5);
  MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_output[0]==(mvdm_host_wow32_test_expected_return ? 0x82 : 0xa5));
  MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_output[1]==(mvdm_host_wow32_test_expected_return ? 0xa0 : 0xa5));
 }
 MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_flush_count==4);
 for(i=0;i<3;i++){
  mvdm_host_wow32_test_expected_map=maps[i];
  MVDM_HOST_WOW32_TEST_CHECK(WKB32MapVirtualKey(&m)==(maps[i]|((maps[i]&0x80000000)?0x8000:0)));
 }
 printf("cases=7 failures=%d; controlled dead-key/DBCS result preservation only\n",mvdm_host_wow32_test_failures);
 return mvdm_host_wow32_test_failures ? 1 : 0;
}
