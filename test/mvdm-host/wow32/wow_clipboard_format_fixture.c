/* Independent bounded ownership witness. The exact extracted original body
 * runs with controlled native acceptance, never the user's Clipboard. */
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
typedef WORD HAND16;
typedef uintptr_t VPVOID;
typedef struct { WORD f1,f2; } SETCLIPBOARDDATA16,*PSETCLIPBOARDDATA16;
typedef SETCLIPBOARDDATA16 *PVDMFRAME;
#pragma pack(push,2)
typedef struct {short mm,xExt,yExt;WORD hMF;} METAFILEPICT16,*LPMETAFILEPICT16;
#pragma pack(pop)
static UINT CFOLEObjectDescriptor=0xc001,CFOLELinkSrcDescriptor=0xc002;
#define CFOLE_ANSI_TO_UNICODE 1
static unsigned mvdm_host_wow32_test_allocations,mvdm_host_wow32_test_freed,mvdm_host_wow32_test_metas,mvdm_host_wow32_test_meta_freed,mvdm_host_wow32_test_cached,mvdm_host_wow32_test_cached_handle;
static BOOL mvdm_host_wow32_test_native_accept, mvdm_host_wow32_test_conversion_fail;
static unsigned mvdm_host_wow32_test_native_calls;
static HANDLE mvdm_host_wow32_test_copy_handle;
static METAFILEPICT16 mvdm_host_wow32_test_guest={MM_ANISOTROPIC,10,20,7};
static HGLOBAL mvdm_host_wow32_test_host_alloc(UINT flags,SIZE_T size){HGLOBAL h;if(mvdm_host_wow32_test_conversion_fail)return NULL;h=GlobalAlloc(flags,size);if(h){++mvdm_host_wow32_test_allocations;mvdm_host_wow32_test_copy_handle=h;}return h;}
static HGLOBAL mvdm_host_wow32_test_host_free(HGLOBAL h){HGLOBAL result=GlobalFree(h);if(!result&&h)++mvdm_host_wow32_test_freed;return result;}
static BOOL mvdm_host_wow32_test_host_delete_meta(HMETAFILE h){if(h)++mvdm_host_wow32_test_meta_freed;return TRUE;}
static HANDLE mvdm_host_wow32_test_host_set(UINT f,HANDLE h){(void)f;++mvdm_host_wow32_test_native_calls;return mvdm_host_wow32_test_native_accept?h:NULL;}
static VPVOID GlobalLock16(WORD h,int *bytes){if(bytes)*bytes=sizeof(mvdm_host_wow32_test_guest);return h?(VPVOID)&mvdm_host_wow32_test_guest:0;}
static void GlobalUnlock16(WORD h){(void)h;}
static HANDLE Copyh16Toh32(int n,void *p){HANDLE h=mvdm_host_wow32_test_host_alloc(GMEM_MOVEABLE,n);(void)p;return h;}
static HANDLE CopyDropFilesFrom16(WORD h){(void)h;return mvdm_host_wow32_test_host_alloc(GMEM_MOVEABLE,32);}
static HANDLE W32ConvertObjDescriptor(HANDLE h,int d){(void)h;(void)d;return mvdm_host_wow32_test_host_alloc(GMEM_MOVEABLE,32);}
static HMETAFILE HMFFromWinMetaFile(WORD h,BOOL b){(void)h;(void)b;++mvdm_host_wow32_test_metas;return (HMETAFILE)(uintptr_t)0x1234;}
static void WU32ICBStoreHandle(WORD f,WORD h){(void)f;++mvdm_host_wow32_test_cached;mvdm_host_wow32_test_cached_handle=h;}
#define FASTCALL
#define GETARGPTR(frame,size,p) ((p)=(frame))
#define FREEARGPTR(p) ((void)(p))
#define GETMISCPTR(v,p) ((p)=(LPBYTE)(v))
#define FREEMISCPTR(p) ((void)(p))
#define FETCHSHORT(v) (v)
#define FETCHWORD(v) (v)
#define WORD32(v) (v)
#define HBITMAP32(v) ((HBITMAP)(uintptr_t)(v))
#define HPALETTE32(v) ((HPALETTE)(uintptr_t)(v))
#define WOW32ASSERT(v) ((void)0)
#define LOGDEBUG(a,b) ((void)0)
#define RETURN(v) return (v)
#define WOWGLOBALALLOC mvdm_host_wow32_test_host_alloc
#define GlobalAlloc mvdm_host_wow32_test_host_alloc
#define GlobalFree mvdm_host_wow32_test_host_free
#define DeleteMetaFile mvdm_host_wow32_test_host_delete_meta
#define SetClipboardData mvdm_host_wow32_test_host_set
#include "selected-set-clipboard.inc"
int main(int argc,char **argv){
 const WORD formats[]={CF_TEXT,CF_HDROP,CF_METAFILEPICT,CF_DSPMETAFILEPICT,0xc001,0xc002};
 unsigned i,mode,empty,failures=0,cases=0;
 BOOL strict=argc==2&&!strcmp(argv[1],"--expect-fixed");
 for(empty=0;empty<2;++empty)for(mode=0;mode<2;++mode)for(i=0;i<sizeof(formats)/sizeof(formats[0]);++i){
  SETCLIPBOARDDATA16 arg={formats[i],empty?0:0x55};ULONG result;
  unsigned expected_meta=!empty&&(formats[i]==CF_METAFILEPICT||formats[i]==CF_DSPMETAFILEPICT);
  mvdm_host_wow32_test_allocations=mvdm_host_wow32_test_freed=mvdm_host_wow32_test_metas=mvdm_host_wow32_test_meta_freed=mvdm_host_wow32_test_cached=mvdm_host_wow32_test_cached_handle=mvdm_host_wow32_test_native_calls=0;mvdm_host_wow32_test_copy_handle=NULL;mvdm_host_wow32_test_native_accept=(BOOL)mode;
  result=WU32SetClipboardData(&arg);++cases;
  printf("format=%u accepted=%u empty=%u result=%lu cached=%u guest=%u copies=%u freed=%u metafiles=%u meta_freed=%u\n",formats[i],mode,empty,result,mvdm_host_wow32_test_cached,mvdm_host_wow32_test_cached_handle,mvdm_host_wow32_test_allocations,mvdm_host_wow32_test_freed,mvdm_host_wow32_test_metas,mvdm_host_wow32_test_meta_freed);
  if(strict){
   unsigned expected_cache=empty||mode;
   if(mvdm_host_wow32_test_native_calls!=1||result!=(!empty&&mode?0x55:0)||mvdm_host_wow32_test_cached!=expected_cache||
      mvdm_host_wow32_test_cached_handle!=(expected_cache&&!empty?0x55:0)||mvdm_host_wow32_test_allocations!=!empty||
      mvdm_host_wow32_test_freed!=(!empty&&!mode)||mvdm_host_wow32_test_metas!=expected_meta||
      mvdm_host_wow32_test_meta_freed!=(expected_meta&&!mode)){
    fprintf(stderr,"ownership assertion failed for format=%u accepted=%u empty=%u\n",formats[i],mode,empty);++failures;
   }
  }
  /* Fixture disposal after observation is not product cleanup evidence. */
  if(mvdm_host_wow32_test_copy_handle&&mvdm_host_wow32_test_allocations>mvdm_host_wow32_test_freed)mvdm_host_wow32_test_host_free(mvdm_host_wow32_test_copy_handle);
 }
 mvdm_host_wow32_test_conversion_fail=TRUE;mvdm_host_wow32_test_native_accept=TRUE;
 for(i=0;i<sizeof(formats)/sizeof(formats[0]);++i){
  SETCLIPBOARDDATA16 arg={formats[i],0x55};ULONG result;
  mvdm_host_wow32_test_allocations=mvdm_host_wow32_test_freed=mvdm_host_wow32_test_metas=mvdm_host_wow32_test_meta_freed=mvdm_host_wow32_test_cached=mvdm_host_wow32_test_cached_handle=mvdm_host_wow32_test_native_calls=0;
  result=WU32SetClipboardData(&arg);++cases;
  if(result||mvdm_host_wow32_test_native_calls||mvdm_host_wow32_test_cached||mvdm_host_wow32_test_allocations||mvdm_host_wow32_test_freed||mvdm_host_wow32_test_metas||mvdm_host_wow32_test_meta_freed){
   fprintf(stderr,"conversion failure became delayed rendering: format=%u\n",formats[i]);++failures;
  }
 }
 printf("cases=%u strict=%u failures=%u\n",cases,strict,failures);
 return failures?1:0;
}
