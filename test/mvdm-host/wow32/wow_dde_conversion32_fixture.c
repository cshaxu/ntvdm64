/* Exact conversion body with bounded allocation/registration doubles. */
#include <windows.h>
#include <dde.h>
#include <stdio.h>
#include <string.h>
typedef WORD HAND16;
typedef DWORD VPVOID;
typedef struct {WORD Msg,Format,Flags;HAND16 h16;} DDEINFO,*PDDEINFO;
typedef struct {short mm,xExt,yExt;HAND16 hMF;} METAFILEPICT16,*LPMETAFILEPICT16;
typedef struct {WORD status,cfFormat;HANDLE Value;} DDEDATA32;
typedef struct {HANDLE h[3];unsigned count;} DDECONVERSION,*PDDECONVERSION;
#define DDE_METAFILE 4
static BOOL mvdm_host_wow32_test_draw;
static BYTE mvdm_host_wow32_test_locks[16];
static BYTE mvdm_host_wow32_test_guest[4][64],mvdm_host_wow32_test_native[16][64],mvdm_host_wow32_test_live[16];
static unsigned mvdm_host_wow32_test_next_handle,mvdm_host_wow32_test_allocs,mvdm_host_wow32_test_fail_alloc,mvdm_host_wow32_test_marks,mvdm_host_wow32_test_fail_mark,mvdm_host_wow32_test_invalid,mvdm_host_wow32_test_read_after_mark;
static unsigned mvdm_host_wow32_test_live_count(void){unsigned i,n=0;for(i=1;i<16;++i)n+=mvdm_host_wow32_test_live[i];return n;}
static HANDLE mvdm_host_wow32_test_alloc32(UINT flags,SIZE_T size){unsigned n;(void)flags;(void)size;++mvdm_host_wow32_test_allocs;if(mvdm_host_wow32_test_allocs==mvdm_host_wow32_test_fail_alloc)return NULL;n=++mvdm_host_wow32_test_next_handle;mvdm_host_wow32_test_live[n]=1;return mvdm_host_wow32_test_native[n];}
static void *mvdm_host_wow32_test_lock32(HANDLE h){unsigned i;for(i=1;i<16;++i)if(h==mvdm_host_wow32_test_native[i]){if(!mvdm_host_wow32_test_live[i]||mvdm_host_wow32_test_locks[i])++mvdm_host_wow32_test_invalid;mvdm_host_wow32_test_locks[i]=1;return h;}++mvdm_host_wow32_test_invalid;return h;}
static HANDLE mvdm_host_wow32_test_free32(HANDLE h){unsigned i;for(i=1;i<16;++i)if(h==mvdm_host_wow32_test_native[i]){if(!mvdm_host_wow32_test_live[i]||mvdm_host_wow32_test_locks[i])++mvdm_host_wow32_test_invalid;mvdm_host_wow32_test_live[i]=0;return NULL;}++mvdm_host_wow32_test_invalid;return h;}
static VPVOID mvdm_host_wow32_test_lock16(HAND16 h,int *size){if(!h||h>3)++mvdm_host_wow32_test_invalid;if(size)*size=16;return h;}
static WORD mvdm_host_wow32_test_fetch(void *p){if(p==&((LPMETAFILEPICT16)mvdm_host_wow32_test_guest[2])->hMF)mvdm_host_wow32_test_read_after_mark=mvdm_host_wow32_test_marks;return *(WORD *)p;}
static BOOL mvdm_host_wow32_test_add(HAND16 t,HAND16 f,HAND16 h,HANDLE n,PDDEINFO i){(void)t;(void)f;(void)i;return h&&n&&++mvdm_host_wow32_test_marks!=mvdm_host_wow32_test_fail_mark;}
static BOOL mvdm_host_wow32_test_track(PDDECONVERSION c,HAND16 t,HAND16 f,HAND16 h,HANDLE n,PDDEINFO i){if(!mvdm_host_wow32_test_add(t,f,h,n,i))return FALSE;c->h[c->count++]=n;return TRUE;}
static void mvdm_host_wow32_test_rollback(PDDECONVERSION c,HAND16 t,HAND16 f){(void)t;(void)f;while(c->count)mvdm_host_wow32_test_free32(c->h[--c->count]);}
#define LOGDEBUG(level,args) ((void)0)
#define WOW32ASSERT(x) ((void)0)
#define WOWGLOBALALLOC GlobalAlloc
#define GlobalAlloc mvdm_host_wow32_test_alloc32
#define GlobalLock mvdm_host_wow32_test_lock32
static void mvdm_host_wow32_test_unlock32(HANDLE h){
 unsigned i;
 for(i=1;i<16;++i)if(h==mvdm_host_wow32_test_native[i]){
  if(!mvdm_host_wow32_test_live[i]||!mvdm_host_wow32_test_locks[i])++mvdm_host_wow32_test_invalid;
  mvdm_host_wow32_test_locks[i]=0;
  return;
 }
 ++mvdm_host_wow32_test_invalid;
}
#define GlobalUnlock mvdm_host_wow32_test_unlock32
#define GlobalFree mvdm_host_wow32_test_free32
#define DeleteMetaFile(h) ((BOOL)(mvdm_host_wow32_test_free32(h)==NULL))
#define GlobalLock16 mvdm_host_wow32_test_lock16
#define GlobalUnlock16(h) ((void)(h))
#define GETMISCPTR(v,p) ((p)=(void *)mvdm_host_wow32_test_guest[v])
#define FREEMISCPTR(p) ((void)(p))
#define FETCHWORD(s) mvdm_host_wow32_test_fetch(&(s))
#define FETCHSHORT(s) (*(short *)&(s))
#define HBITMAP32(h) ((HANDLE)(ULONG_PTR)(h))
#define HPALETTE32(h) ((HANDLE)(ULONG_PTR)(h))
#define Copyh16Toh32(cb,p) mvdm_host_wow32_test_alloc32(0,cb)
#define HMFFromWinMetaFile(h,f) mvdm_host_wow32_test_alloc32(0,16)
#define DDEIsTargetMSDraw(h) mvdm_host_wow32_test_draw
#define DDEAddhandle mvdm_host_wow32_test_add
#define DDETrackhandle mvdm_host_wow32_test_track
#define DDERollback32 mvdm_host_wow32_test_rollback
#include "conversion32-body.h"
int main(void){
 static const struct {WORD message,format;BOOL draw;unsigned handles;} cases[]={
  {WM_DDE_DATA,CF_METAFILEPICT,FALSE,3},{WM_DDE_POKE,CF_METAFILEPICT,FALSE,3},
  {WM_DDE_DATA,CF_TEXT,FALSE,1},{WM_DDE_POKE,CF_TEXT,FALSE,1},
  {WM_DDE_DATA,CF_DIB,FALSE,2},{WM_DDE_POKE,CF_DIB,FALSE,2},
  {WM_DDE_DATA,CF_METAFILEPICT,TRUE,3},{WM_DDE_POKE,CF_METAFILEPICT,TRUE,1}
 };
 unsigned mode,which,errors=0;
 for(mode=0;mode<ARRAYSIZE(cases);mode++)for(which=0;which<6;which++){
  DDEINFO info={cases[mode].message,0,0,0};DDECONVERSION c={0};HANDLE result;
  unsigned i,count=cases[mode].handles,ok,expected_marks;
  memset(mvdm_host_wow32_test_guest,0,sizeof mvdm_host_wow32_test_guest);memset(mvdm_host_wow32_test_native,0,sizeof mvdm_host_wow32_test_native);memset(mvdm_host_wow32_test_live,0,sizeof mvdm_host_wow32_test_live);
  memset(mvdm_host_wow32_test_locks,0,sizeof mvdm_host_wow32_test_locks);
  mvdm_host_wow32_test_next_handle=mvdm_host_wow32_test_allocs=mvdm_host_wow32_test_marks=mvdm_host_wow32_test_invalid=mvdm_host_wow32_test_read_after_mark=0;
  mvdm_host_wow32_test_fail_mark=which<=2?which:0;mvdm_host_wow32_test_fail_alloc=which>2?which-2:0;mvdm_host_wow32_test_draw=cases[mode].draw;
  ((DDEDATA *)mvdm_host_wow32_test_guest[1])->cfFormat=cases[mode].format;*(HAND16 *)((DDEDATA *)mvdm_host_wow32_test_guest[1])->Value=2;
  ((LPMETAFILEPICT16)mvdm_host_wow32_test_guest[2])->mm=1;((LPMETAFILEPICT16)mvdm_host_wow32_test_guest[2])->hMF=3;
  result=DDECopyhData32(1,2,1,&info,&c);
  for(i=1;i<=mvdm_host_wow32_test_next_handle;i++)if(mvdm_host_wow32_test_locks[i])++mvdm_host_wow32_test_invalid;
  ok=(!mvdm_host_wow32_test_fail_mark||mvdm_host_wow32_test_fail_mark>=count)&&(!mvdm_host_wow32_test_fail_alloc||mvdm_host_wow32_test_fail_alloc>count);
  expected_marks=ok?count-1:mvdm_host_wow32_test_fail_mark?mvdm_host_wow32_test_fail_mark:mvdm_host_wow32_test_fail_alloc==3?1:0;
  printf("case=%u mode=%u result_nonzero=%u live=%u invalid=%u marks=%u hMF_read_after_marks=%u\n",
         which,mode,result!=NULL,mvdm_host_wow32_test_live_count(),mvdm_host_wow32_test_invalid,mvdm_host_wow32_test_marks,mvdm_host_wow32_test_read_after_mark);
  if(mvdm_host_wow32_test_invalid||!!result!=ok||mvdm_host_wow32_test_live_count()!=ok*count||mvdm_host_wow32_test_marks!=expected_marks||
     mvdm_host_wow32_test_read_after_mark!=(count==3&&mvdm_host_wow32_test_fail_mark!=1&&mvdm_host_wow32_test_fail_alloc!=1&&mvdm_host_wow32_test_fail_alloc!=2))++errors;
 }
 printf("conversion32_errors=%u guest_proof=0\n",errors);return errors?1:0;
}
