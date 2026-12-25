/* Exact original spool bodies with isolated native/Win16 boundaries.
 * ClosePrinter consumes the native handle even when it reports failure. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winspool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef DWORD VPVOID;
typedef WORD HAND16;
typedef DWORD *PDWORD16;
typedef struct { DWORD f1,f2; } mvdm_host_wow32_test_args;
typedef mvdm_host_wow32_test_args OPENJOB16,CLOSEJOB16,*POPENJOB16,*PCLOSEJOB16;
typedef struct { mvdm_host_wow32_test_args args; } VDMFRAME,*PVDMFRAME;
typedef struct { char *name; ULONG (*lpfn)(); } DLLENTRYPOINTS;
enum { WOW_OpenPrinterA=3,WOW_StartDocPrinterA=4,WOW_EndDocPrinter=7,
       WOW_ClosePrinter=8,WOW_SPOOLERAPI_COUNT=15 };
static DLLENTRYPOINTS spoolerapis[15];
static WORD gUser16hInstance=0x1234;
static unsigned mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures,mvdm_host_wow32_test_native_live,mvdm_host_wow32_test_carrier_live,mvdm_host_wow32_test_locks,mvdm_host_wow32_test_closes,mvdm_host_wow32_test_starts,mvdm_host_wow32_test_frees;
static int mvdm_host_wow32_test_open_fail,mvdm_host_wow32_test_start_fail,mvdm_host_wow32_test_close_fail,mvdm_host_wow32_test_end_fail,mvdm_host_wow32_test_alloc_fail,mvdm_host_wow32_test_lock_fail,mvdm_host_wow32_test_profile_missing;
static DWORD mvdm_host_wow32_test_carrier;
static HANDLE mvdm_host_wow32_test_local_handle=(HANDLE)0x12340022;
static void mvdm_host_wow32_test_check(int ok,const char *label){++mvdm_host_wow32_test_checks;if(!ok){++mvdm_host_wow32_test_failures;printf("FAIL %s\n",label);}}
static HANDLE mvdm_host_wow32_test_local_alloc(WORD flags,INT bytes,HANDLE instance){
    mvdm_host_wow32_test_check(flags==LMEM_MOVEABLE&&bytes==4&&instance==(HANDLE)0x1234,"carrier owner/layout");
    if(mvdm_host_wow32_test_alloc_fail)return NULL;mvdm_host_wow32_test_carrier_live=1;mvdm_host_wow32_test_carrier=0xa5a5a5a5;return mvdm_host_wow32_test_local_handle;
}
static VPVOID mvdm_host_wow32_test_local_lock(HANDLE h){
    if(!h||mvdm_host_wow32_test_lock_fail)return 0;
    mvdm_host_wow32_test_check(h==mvdm_host_wow32_test_local_handle&&mvdm_host_wow32_test_carrier_live,"lock owned carrier");++mvdm_host_wow32_test_locks;return 0x12340100;
}
static BOOL mvdm_host_wow32_test_local_unlock(HANDLE h){mvdm_host_wow32_test_check(h==mvdm_host_wow32_test_local_handle&&mvdm_host_wow32_test_locks>0,"balanced unlock");--mvdm_host_wow32_test_locks;return FALSE;}
static HANDLE mvdm_host_wow32_test_local_free(HANDLE h){mvdm_host_wow32_test_check(h==mvdm_host_wow32_test_local_handle&&mvdm_host_wow32_test_carrier_live&&!mvdm_host_wow32_test_locks,"free unlocked carrier");mvdm_host_wow32_test_carrier_live=0;++mvdm_host_wow32_test_frees;return NULL;}
static ULONG mvdm_host_wow32_test_open_printer(char *name,HANDLE *h,PRINTER_DEFAULTS *d){
    (void)name;(void)d;if(mvdm_host_wow32_test_open_fail){SetLastError(ERROR_ACCESS_DENIED);return FALSE;}
    *h=(HANDLE)19;mvdm_host_wow32_test_native_live=1;return TRUE;
}
static ULONG mvdm_host_wow32_test_start_doc(HANDLE h,DWORD level,LPBYTE info){
    (void)level;(void)info;mvdm_host_wow32_test_check(h==(HANDLE)19&&mvdm_host_wow32_test_native_live,"start owned printer");++mvdm_host_wow32_test_starts;
    if(mvdm_host_wow32_test_start_fail){SetLastError(ERROR_DISK_FULL);return 0;}return 13;
}
static ULONG mvdm_host_wow32_test_end_doc(HANDLE h){mvdm_host_wow32_test_check(h==(HANDLE)19&&mvdm_host_wow32_test_native_live,"end owned printer");if(mvdm_host_wow32_test_end_fail){SetLastError(ERROR_WRITE_FAULT);return 0;}return TRUE;}
static ULONG mvdm_host_wow32_test_close_printer(HANDLE h){
    mvdm_host_wow32_test_check(h==(HANDLE)19&&mvdm_host_wow32_test_native_live,"close owned printer once");mvdm_host_wow32_test_native_live=0;++mvdm_host_wow32_test_closes;
    SetLastError(ERROR_INVALID_PRINTER_STATE);return !mvdm_host_wow32_test_close_fail;
}
static BOOL mvdm_host_wow32_test_driver_name(char *port,char *out){(void)port;strcpy(out,"fixture");return !mvdm_host_wow32_test_profile_missing;}
static LPDEVMODE mvdm_host_wow32_test_default_mode(char *name){(void)name;return calloc(1,sizeof(DEVMODE));}
static BOOL mvdm_host_wow32_test_load_apis(char *name,DLLENTRYPOINTS *p,int n){(void)name;(void)p;(void)n;return FALSE;}
#define FASTCALL __fastcall
#define GETARGPTR(frame,size,arg) ((void)(size),(arg)=&(frame)->args)
#define FREEARGPTR(arg) ((void)(arg))
#define GETPSZPTR(v,p) ((p)=(char *)(v))
#define FREEPSZPTR(p) ((void)(p))
#define GETMISCPTR(v,p) ((void)(v),(p)=(LPBYTE)&mvdm_host_wow32_test_carrier)
#define FREEMISCPTR(p) ((void)(p))
#define RETURN(value) return (value)
#define LOGDEBUG(a,b) ((void)0)
#define LocalAlloc16 mvdm_host_wow32_test_local_alloc
#define LocalLock16 mvdm_host_wow32_test_local_lock
#define LocalUnlock16 mvdm_host_wow32_test_local_unlock
#define LocalFree16 mvdm_host_wow32_test_local_free
#define GetDriverName mvdm_host_wow32_test_driver_name
#define GetDefaultDevMode32 mvdm_host_wow32_test_default_mode
#define LoadLibraryAndGetProcAddresses mvdm_host_wow32_test_load_apis
#define malloc_w malloc
#define malloc_w_strcpy_vp16to32(v,a,b) _strdup((char *)(v))
#define free_w free
WORD GetPrn16(HANDLE h);
HANDLE Prn32(WORD h);
VOID FreePrn(WORD h);
#include "spool_exact.h"
static void mvdm_host_wow32_test_reset(void){
    mvdm_host_wow32_test_native_live=mvdm_host_wow32_test_carrier_live=mvdm_host_wow32_test_locks=mvdm_host_wow32_test_closes=mvdm_host_wow32_test_starts=mvdm_host_wow32_test_frees=0;
    mvdm_host_wow32_test_open_fail=mvdm_host_wow32_test_start_fail=mvdm_host_wow32_test_close_fail=mvdm_host_wow32_test_end_fail=mvdm_host_wow32_test_alloc_fail=mvdm_host_wow32_test_lock_fail=mvdm_host_wow32_test_profile_missing=0;
}
static ULONG mvdm_host_wow32_test_open_job(void){VDMFRAME frame={{(DWORD)"port",(DWORD)"title"}};return WG32OpenJob(&frame);}
int main(void){
    int e,c;ULONG result;VDMFRAME frame={{0x22,0}};
    spoolerapis[WOW_OpenPrinterA].lpfn=(ULONG(*)())mvdm_host_wow32_test_open_printer;
    spoolerapis[WOW_StartDocPrinterA].lpfn=(ULONG(*)())mvdm_host_wow32_test_start_doc;
    spoolerapis[WOW_EndDocPrinter].lpfn=(ULONG(*)())mvdm_host_wow32_test_end_doc;
    spoolerapis[WOW_ClosePrinter].lpfn=(ULONG(*)())mvdm_host_wow32_test_close_printer;
    for(e=0;e<2;e++)for(c=0;c<2;c++){
        mvdm_host_wow32_test_reset();mvdm_host_wow32_test_check(mvdm_host_wow32_test_open_job()==0x22,"normal open alias");
        mvdm_host_wow32_test_check(mvdm_host_wow32_test_native_live&&mvdm_host_wow32_test_carrier_live&&!mvdm_host_wow32_test_locks&&mvdm_host_wow32_test_carrier==19,"normal carrier payload");
        mvdm_host_wow32_test_end_fail=e;mvdm_host_wow32_test_close_fail=c;result=WG32CloseJob(&frame);
        mvdm_host_wow32_test_check(result==(c?ERROR_INVALID_PRINTER_STATE:TRUE),"original close result precedence");
        mvdm_host_wow32_test_check(!mvdm_host_wow32_test_native_live&&!mvdm_host_wow32_test_carrier_live&&!mvdm_host_wow32_test_locks&&mvdm_host_wow32_test_closes==1&&mvdm_host_wow32_test_frees==1,"close consumes handle on success and failure");
    }
    mvdm_host_wow32_test_reset();mvdm_host_wow32_test_profile_missing=1;mvdm_host_wow32_test_check(!mvdm_host_wow32_test_open_job()&&!mvdm_host_wow32_test_native_live&&!mvdm_host_wow32_test_carrier_live,"no-profile original zero");
    mvdm_host_wow32_test_reset();mvdm_host_wow32_test_open_fail=1;mvdm_host_wow32_test_check(mvdm_host_wow32_test_open_job()==ERROR_ACCESS_DENIED&&!mvdm_host_wow32_test_native_live&&!mvdm_host_wow32_test_starts&&!mvdm_host_wow32_test_closes,"open provider failure does not close unowned handle");
    mvdm_host_wow32_test_reset();mvdm_host_wow32_test_start_fail=1;mvdm_host_wow32_test_check(mvdm_host_wow32_test_open_job()==ERROR_DISK_FULL,"start error preserved across cleanup");
    mvdm_host_wow32_test_check(!mvdm_host_wow32_test_native_live&&mvdm_host_wow32_test_closes==1&&!mvdm_host_wow32_test_carrier_live,"failed start retires native handle");
    /* Original LocalLock16(0) returns0. A private fresh non-discardable
     * carrier cannot independently disappear before its immediate lock. */
    mvdm_host_wow32_test_reset();mvdm_host_wow32_test_alloc_fail=1;
    mvdm_host_wow32_test_check(mvdm_host_wow32_test_open_job()==0,"allocation failure returns zero");
    mvdm_host_wow32_test_check(!mvdm_host_wow32_test_native_live&&mvdm_host_wow32_test_closes==1&&!mvdm_host_wow32_test_carrier_live&&!mvdm_host_wow32_test_locks,"allocation failure closes native printer");
    mvdm_host_wow32_test_reset();mvdm_host_wow32_test_carrier_live=1;mvdm_host_wow32_test_lock_fail=1;mvdm_host_wow32_test_check(Prn32(0x22)==NULL,"failed carrier lock has defined null result");
    printf("WOW_SPOOL_FAILURE checks=%u failures=%u\n",mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures);return mvdm_host_wow32_test_failures?1:0;
}
