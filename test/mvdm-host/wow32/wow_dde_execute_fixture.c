/* Exact forward EXECUTE case with bounded allocation and alias doubles. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef WORD HAND16, HWND16;
typedef DWORD VPVOID;
#include "execute_types.h"
typedef struct { struct { WORD hwnd,wMsg,wParam; LONG lParam; } WndProc; } PARM16;
typedef struct { PARM16 Parm16; LONG uParam,lParam; PDDECONVERSION ddePostConversion; } MSGPARAMEX,*LPMSGPARAMEX;
static unsigned mvdm_host_wow32_test_mode,mvdm_host_wow32_test_locks,mvdm_host_wow32_test_unlocks,mvdm_host_wow32_test_native_live,mvdm_host_wow32_test_duplicate_live,mvdm_host_wow32_test_tracked,mvdm_host_wow32_test_errors,mvdm_host_wow32_test_cases;
static BYTE mvdm_host_wow32_test_data[16]="command",mvdm_host_wow32_test_copy[16],mvdm_host_wow32_test_duplicate[16];
#define WOWDDE_POSTMESSAGE 1
#define FULLHWND32(v) ((HWND)(ULONG_PTR)(v))
#define LOGDEBUG(l,a) ((void)0)
#define GETMISCPTR(v,p) ((p)=(LPBYTE)(ULONG_PTR)(v))
#define FREEMISCPTR(p) ((void)0)
#define FLUSHVDMPTR(v,n,p) ((void)0)
static VPVOID mvdm_host_wow32_test_lock16(HAND16 h,INT *cb){
 if(cb)*cb=mvdm_host_wow32_test_mode==1?0:8;
 if(mvdm_host_wow32_test_mode==1)return 0;
 if(h==11){++mvdm_host_wow32_test_locks;return (VPVOID)mvdm_host_wow32_test_data;}
 return (VPVOID)mvdm_host_wow32_test_duplicate;
}
static BOOL mvdm_host_wow32_test_unlock16(HAND16 h){if(h==11){++mvdm_host_wow32_test_unlocks;--mvdm_host_wow32_test_locks;}return TRUE;}
static VPVOID mvdm_host_wow32_test_alloc16(UINT f,INT cb,HAND16 *h){(void)f;(void)cb;if(mvdm_host_wow32_test_mode==4)return 0;*h=12;mvdm_host_wow32_test_duplicate_live=1;return (VPVOID)mvdm_host_wow32_test_duplicate;}
static HAND16 mvdm_host_wow32_test_free16(VPVOID p){(void)p;mvdm_host_wow32_test_duplicate_live=0;return 0;}
static HANDLE mvdm_host_wow32_test_alloc32(UINT f,INT cb){(void)f;(void)cb;if(mvdm_host_wow32_test_mode==2)return NULL;mvdm_host_wow32_test_native_live=1;return mvdm_host_wow32_test_copy;}
static HANDLE mvdm_host_wow32_test_free32(HANDLE h){if(h)mvdm_host_wow32_test_native_live=0;return NULL;}
static HANDLE mvdm_host_wow32_test_pair(HWND16 to,WORD from,HAND16 h){(void)to;(void)from;(void)h;return mvdm_host_wow32_test_mode>=3&&mvdm_host_wow32_test_mode!=6?(HANDLE)mvdm_host_wow32_test_data:NULL;}
static BOOL mvdm_host_wow32_test_add(HWND16 to,WORD from,HAND16 h,HANDLE mem,PDDEINFO info){(void)to;(void)from;(void)h;(void)mem;(void)info;if(mvdm_host_wow32_test_mode==5||mvdm_host_wow32_test_mode==6)return FALSE;++mvdm_host_wow32_test_tracked;return TRUE;}
static DDECONVERSION mvdm_host_wow32_test_posted;
static unsigned mvdm_host_wow32_test_owner;
static BOOL mvdm_host_wow32_test_track(PDDECONVERSION c,HWND16 to,WORD from,HAND16 h,HANDLE mem,PDDEINFO info){if(!c || (c==&mvdm_host_wow32_test_posted)!=mvdm_host_wow32_test_owner)++mvdm_host_wow32_test_errors;return mvdm_host_wow32_test_add(to,from,h,mem,info);}
#define GlobalLock16 mvdm_host_wow32_test_lock16
#define GlobalUnlock16 mvdm_host_wow32_test_unlock16
#define GlobalAllocLock16 mvdm_host_wow32_test_alloc16
#define GlobalUnlockFree16 mvdm_host_wow32_test_free16
#define GlobalAlloc mvdm_host_wow32_test_alloc32
#define WOWGLOBALALLOC(flags, bytes) GlobalAlloc(flags, bytes)
#define GlobalLock(h) ((LPVOID)(h))
#define GlobalUnlock(h) ((void)0)
#define GlobalFree mvdm_host_wow32_test_free32
#define DDEFindPair32 mvdm_host_wow32_test_pair
#define DDEAddhandle mvdm_host_wow32_test_add
#define DDETrackhandle mvdm_host_wow32_test_track
#include "execute_body.h"
#define MVDM_HOST_WOW32_TEST_CHECK(x) do{++mvdm_host_wow32_test_cases;if(!(x)){++mvdm_host_wow32_test_errors;printf("FAIL mode=%u line=%u\n",mvdm_host_wow32_test_mode,__LINE__);}}while(0)
int main(void){
 for(mvdm_host_wow32_test_owner=0;mvdm_host_wow32_test_owner<2;++mvdm_host_wow32_test_owner)for(mvdm_host_wow32_test_mode=0;mvdm_host_wow32_test_mode<7;++mvdm_host_wow32_test_mode){
  MSGPARAMEX m={0};BOOL ok;
  if(mvdm_host_wow32_test_owner)m.ddePostConversion=&mvdm_host_wow32_test_posted;
  mvdm_host_wow32_test_locks=3;mvdm_host_wow32_test_unlocks=mvdm_host_wow32_test_native_live=mvdm_host_wow32_test_duplicate_live=mvdm_host_wow32_test_tracked=0;
  m.Parm16.WndProc.hwnd=1;m.Parm16.WndProc.wParam=2;
  m.Parm16.WndProc.wMsg=WM_DDE_EXECUTE;m.Parm16.WndProc.lParam=MAKELONG(0,11);
  ok=execute(&m,WOWDDE_POSTMESSAGE);
  MVDM_HOST_WOW32_TEST_CHECK(ok);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_locks==3);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_unlocks==(mvdm_host_wow32_test_mode==1?0u:1u));
  if(mvdm_host_wow32_test_mode==2||mvdm_host_wow32_test_mode==4||mvdm_host_wow32_test_mode==5||mvdm_host_wow32_test_mode==6){MVDM_HOST_WOW32_TEST_CHECK(!m.lParam);MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_native_live&&!mvdm_host_wow32_test_duplicate_live&&!mvdm_host_wow32_test_tracked);}
  else{MVDM_HOST_WOW32_TEST_CHECK(m.lParam==(LONG)mvdm_host_wow32_test_copy&&mvdm_host_wow32_test_native_live&&mvdm_host_wow32_test_tracked==1);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_mode==1||memcmp(mvdm_host_wow32_test_copy,mvdm_host_wow32_test_data,8)==0);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_duplicate_live==(mvdm_host_wow32_test_mode==3?1u:0u));}
 }
 printf("DDE_EXECUTE cases=%u errors=%u modes=7 guest_proof=0\n",mvdm_host_wow32_test_cases,mvdm_host_wow32_test_errors);
 return mvdm_host_wow32_test_errors?1:0;
}
