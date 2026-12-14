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
static BYTE guest[32][64],live[32];
static unsigned next_handle,allocs,fail_alloc,marks,fail_mark,invalid;
static unsigned parents;
static BOOL draw;
static BYTE packet[64];
static METAFILEPICT meta;
static unsigned live_count(void){unsigned i,n=0;for(i=1;i<32;++i)n+=live[i];return n;}
static VPVOID alloc16(UINT flags,unsigned size,HAND16 *h){(void)flags;(void)size;++allocs;if(allocs==fail_alloc)return 0;*h=(HAND16)++next_handle;live[*h]=1;return *h;}
static void *view(VPVOID v){if(v>=32||!live[v])++invalid;return guest[v%32];}
static VPVOID lock16(HAND16 h,void *size){(void)size;if(!h||!live[h])++invalid;return h;}
static void release16(VPVOID v){if(!v||!live[v])++invalid;else live[v]=0;}
static HAND16 copy16(int size,LPBYTE data){HAND16 h=0;(void)data;alloc16(0,size,&h);return h;}
static BOOL add(HAND16 to,HAND16 from,HAND16 h,HANDLE n,PDDEINFO info){
 if(info->Flags==DDE_PACKET){
  ++parents;
  if(to!=1||from!=2||n!=packet||info->h16||!live[h])++invalid;
 }
 return h&&++marks!=fail_mark;
}
static BOOL track(PDDECONVERSION c,HAND16 t,HAND16 f,HAND16 h,HANDLE n,PDDEINFO i){if(!add(t,f,h,n,i))return FALSE;c->h[c->count++]=h;return TRUE;}
static void rollback(PDDECONVERSION c,HAND16 t,HAND16 f){(void)t;(void)f;while(c->count)release16(c->h[--c->count]);}
static void fixmeta(LPMETAFILEPICT a,LPMETAFILEPICT16 b){b->mm=(short)a->mm;b->xExt=(short)a->xExt;b->yExt=(short)a->yExt;b->hMF=0;}
#define LOGDEBUG(level,args) ((void)0)
#define WOW32ASSERT(x) ((void)0)
#define GlobalSize(h) 32
#define GlobalLock(h) ((void *)(h))
#define GlobalUnlock(h) ((void)(h))
#define GlobalAllocLock16 alloc16
#define GlobalLock16 lock16
#define GlobalUnlockFree16 release16
#define GlobalUnlock16(h) ((void)(h))
#define GETMISCPTR(v,p) ((p)=view(v))
#define FREEMISCPTR(p) ((void)(p))
#define FLUSHVDMPTR(v,n,p) ((void)(v),(void)(n),(void)(p))
#define STOREWORD(d,s) (*(WORD *)&(d)=(WORD)(s))
#define GETHBITMAP16(h) ((HAND16)(ULONG_PTR)(h))
#define GETHPALETTE16(h) ((HAND16)(ULONG_PTR)(h))
#define Copyh32Toh16 copy16
#define WinMetaFileFromHMF(h,f) copy16(16,NULL)
#define DDEIsTargetMSDraw(h) draw
#define FixMetafile32To16 fixmeta
#define DDEAddhandle add
#define DDETrackhandle track
#define DDERollback16 rollback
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
  memset(guest,0,sizeof guest);memset(live,0,sizeof live);memset(packet,0,sizeof packet);
  next_handle=allocs=marks=invalid=parents=0;fail_mark=which<4?which:0;fail_alloc=which>=4?which-3:0;draw=cases[mode].draw;
  ((DDEDATA *)packet)->cfFormat=cases[mode].format;
  *(HANDLE *)((DDEDATA *)packet)->Value=&meta;
  meta.mm=1;meta.xExt=2;meta.yExt=3;meta.hMF=(HMETAFILE)1;
  result=DDECopyhData16(1,2,packet,&info);
  printf("case=%u which=%u h=%u live=%u invalid=%u marks=%u parents=%u\n",mode,which,result,live_count(),invalid,marks,parents);
  {
   unsigned count=cases[mode].handles;
   unsigned ok=(!fail_mark||fail_mark>count)&&(!fail_alloc||fail_alloc>count);
   /* Only the nested metafile can fail after a child was published. */
   unsigned expected_marks=fail_alloc&&fail_alloc<=count ? (fail_alloc==3 ? 1 : 0) : fail_mark&&fail_mark<=count ? fail_mark : count;
   unsigned expected_parent=expected_marks==count;
   if(invalid||!!result!=ok||live_count()!=ok*count||marks!=expected_marks||parents!=expected_parent){++errors;printf("FAIL mode=%u case=%u\n",mode,which);}
  }
 }
 printf("conversion16_errors=%u guest_proof=0\n",errors);return errors?1:0;
}
