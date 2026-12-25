/* Exact conversion body with bounded memory and service doubles.
 * Detect use after guest release, not a guest allocator or transport test. */
#include <windows.h>
#include <dde.h>
#include <stdio.h>
#include <string.h>
typedef WORD HAND16;
typedef DWORD VPVOID;
typedef struct {WORD Msg,Format,Flags;HAND16 h16;} DDEINFO,*PDDEINFO;
typedef struct {short mm,xExt,yExt;HAND16 hMF;} METAFILEPICT16,*LPMETAFILEPICT16;
typedef struct {WORD status,cfFormat;HAND16 Value;} DDEDATA16;
typedef struct {HAND16 h[3];unsigned count;} DDECONVERSION,*PDDECONVERSION;
#define DDE_PACKET 8
#define DDE_METAFILE 4
static BYTE mvdm_host_wow32_test_guest[32][64],mvdm_host_wow32_test_live[32];
static unsigned mvdm_host_wow32_test_next_handle,mvdm_host_wow32_test_allocs,mvdm_host_wow32_test_fail_alloc,mvdm_host_wow32_test_marks,mvdm_host_wow32_test_fail_mark,mvdm_host_wow32_test_invalid;
static unsigned mvdm_host_wow32_test_parents;
static BOOL mvdm_host_wow32_test_draw;
static BYTE mvdm_host_wow32_test_packet[64];
static METAFILEPICT mvdm_host_wow32_test_meta;
static unsigned mvdm_host_wow32_test_live_count(void){unsigned i,n=0;for(i=1;i<32;++i)n+=mvdm_host_wow32_test_live[i];return n;}
static VPVOID mvdm_host_wow32_test_alloc16(UINT flags,unsigned size,HAND16 *h){(void)flags;(void)size;++mvdm_host_wow32_test_allocs;if(mvdm_host_wow32_test_allocs==mvdm_host_wow32_test_fail_alloc)return 0;*h=(HAND16)++mvdm_host_wow32_test_next_handle;mvdm_host_wow32_test_live[*h]=1;return *h;}
static void *mvdm_host_wow32_test_view(VPVOID v){if(v>=32||!mvdm_host_wow32_test_live[v])++mvdm_host_wow32_test_invalid;return mvdm_host_wow32_test_guest[v%32];}
static VPVOID mvdm_host_wow32_test_lock16(HAND16 h,void *size){(void)size;if(!h||!mvdm_host_wow32_test_live[h])++mvdm_host_wow32_test_invalid;return h;}
static void mvdm_host_wow32_test_release16(VPVOID v){if(!v||!mvdm_host_wow32_test_live[v])++mvdm_host_wow32_test_invalid;else mvdm_host_wow32_test_live[v]=0;}
static HAND16 mvdm_host_wow32_test_copy16(int size,LPBYTE data){HAND16 h=0;(void)data;mvdm_host_wow32_test_alloc16(0,size,&h);return h;}
static BOOL mvdm_host_wow32_test_add(HAND16 to,HAND16 from,HAND16 h,HANDLE n,PDDEINFO info){
 if(info->Flags==DDE_PACKET){
  ++mvdm_host_wow32_test_parents;
  if(to!=1||from!=2||n!=mvdm_host_wow32_test_packet||info->h16||!mvdm_host_wow32_test_live[h])++mvdm_host_wow32_test_invalid;
 }
 return h&&++mvdm_host_wow32_test_marks!=mvdm_host_wow32_test_fail_mark;
}
static BOOL mvdm_host_wow32_test_track(PDDECONVERSION c,HAND16 t,HAND16 f,HAND16 h,HANDLE n,PDDEINFO i){if(!mvdm_host_wow32_test_add(t,f,h,n,i))return FALSE;c->h[c->count++]=h;return TRUE;}
static void mvdm_host_wow32_test_rollback(PDDECONVERSION c,HAND16 t,HAND16 f){(void)t;(void)f;while(c->count)mvdm_host_wow32_test_release16(c->h[--c->count]);}
static void mvdm_host_wow32_test_fixmeta(LPMETAFILEPICT a,LPMETAFILEPICT16 b){b->mm=(short)a->mm;b->xExt=(short)a->xExt;b->yExt=(short)a->yExt;b->hMF=0;}
#define LOGDEBUG(level,args) ((void)0)
#define WOW32ASSERT(x) ((void)0)
#define GlobalSize(h) 32
#define GlobalLock(h) ((void *)(h))
#define GlobalUnlock(h) ((void)(h))
#define GlobalAllocLock16 mvdm_host_wow32_test_alloc16
#define GlobalLock16 mvdm_host_wow32_test_lock16
#define GlobalUnlockFree16 mvdm_host_wow32_test_release16
#define GlobalUnlock16(h) ((void)(h))
#define GETMISCPTR(v,p) ((p)=mvdm_host_wow32_test_view(v))
#define FREEMISCPTR(p) ((void)(p))
#define FLUSHVDMPTR(v,n,p) ((void)(v),(void)(n),(void)(p))
#define STOREWORD(d,s) (*(WORD *)&(d)=(WORD)(s))
#define GETHBITMAP16(h) ((HAND16)(ULONG_PTR)(h))
#define GETHPALETTE16(h) ((HAND16)(ULONG_PTR)(h))
#define Copyh32Toh16 mvdm_host_wow32_test_copy16
#define WinMetaFileFromHMF(h,f) mvdm_host_wow32_test_copy16(16,NULL)
#define DDEIsTargetMSDraw(h) mvdm_host_wow32_test_draw
#define FixMetafile32To16 mvdm_host_wow32_test_fixmeta
#define DDEAddhandle mvdm_host_wow32_test_add
#define DDETrackhandle mvdm_host_wow32_test_track
#define DDERollback16 mvdm_host_wow32_test_rollback
#include "conversion16-body.h"

int main(void){
 static const struct {WORD message,format;BOOL draw;unsigned handles;} cases[]={
  {WM_DDE_DATA,CF_METAFILEPICT,FALSE,3},{WM_DDE_POKE,CF_METAFILEPICT,FALSE,3},
  {WM_DDE_DATA,CF_TEXT,FALSE,1},{WM_DDE_POKE,CF_TEXT,FALSE,1},
  {WM_DDE_DATA,CF_DIB,FALSE,2},{WM_DDE_POKE,CF_DIB,FALSE,2},
  {WM_DDE_DATA,CF_METAFILEPICT,TRUE,3},{WM_DDE_POKE,CF_METAFILEPICT,TRUE,2}
 };
 unsigned mode,which,errors=0;
 for(mode=0;mode<ARRAYSIZE(cases);mode++)for(which=0;which<7;which++){
  DDEINFO info={cases[mode].message,0,0,0};HAND16 result;
  memset(mvdm_host_wow32_test_guest,0,sizeof mvdm_host_wow32_test_guest);memset(mvdm_host_wow32_test_live,0,sizeof mvdm_host_wow32_test_live);memset(mvdm_host_wow32_test_packet,0,sizeof mvdm_host_wow32_test_packet);
  mvdm_host_wow32_test_next_handle=mvdm_host_wow32_test_allocs=mvdm_host_wow32_test_marks=mvdm_host_wow32_test_invalid=mvdm_host_wow32_test_parents=0;mvdm_host_wow32_test_fail_mark=which<4?which:0;mvdm_host_wow32_test_fail_alloc=which>=4?which-3:0;mvdm_host_wow32_test_draw=cases[mode].draw;
  ((DDEDATA *)mvdm_host_wow32_test_packet)->cfFormat=cases[mode].format;
  *(HANDLE *)((DDEDATA *)mvdm_host_wow32_test_packet)->Value=&mvdm_host_wow32_test_meta;
  mvdm_host_wow32_test_meta.mm=1;mvdm_host_wow32_test_meta.xExt=2;mvdm_host_wow32_test_meta.yExt=3;mvdm_host_wow32_test_meta.hMF=(HMETAFILE)1;
  result=DDECopyhData16(1,2,mvdm_host_wow32_test_packet,&info);
  printf("case=%u which=%u h=%u live=%u invalid=%u marks=%u parents=%u\n",mode,which,result,mvdm_host_wow32_test_live_count(),mvdm_host_wow32_test_invalid,mvdm_host_wow32_test_marks,mvdm_host_wow32_test_parents);
  {
   unsigned count=cases[mode].handles;
   unsigned ok=(!mvdm_host_wow32_test_fail_mark||mvdm_host_wow32_test_fail_mark>count)&&(!mvdm_host_wow32_test_fail_alloc||mvdm_host_wow32_test_fail_alloc>count);
   /* Only the nested metafile can fail after a child was published. */
   unsigned expected_marks=mvdm_host_wow32_test_fail_alloc&&mvdm_host_wow32_test_fail_alloc<=count ? (mvdm_host_wow32_test_fail_alloc==3 ? 1 : 0) : mvdm_host_wow32_test_fail_mark&&mvdm_host_wow32_test_fail_mark<=count ? mvdm_host_wow32_test_fail_mark : count;
   unsigned expected_parent=expected_marks==count;
   if(mvdm_host_wow32_test_invalid||!!result!=ok||mvdm_host_wow32_test_live_count()!=ok*count||mvdm_host_wow32_test_marks!=expected_marks||mvdm_host_wow32_test_parents!=expected_parent){++errors;printf("FAIL mode=%u case=%u\n",mode,which);}
  }
 }
 printf("conversion16_errors=%u guest_proof=0\n",errors);return errors?1:0;
}
