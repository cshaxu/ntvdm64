/* Exact selected source bodies; all Registry, spooler and file mutations
 * are isolated providers. This is not evidence of a deployed fax driver. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winspool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned mvdm_host_wow32_test_checks, mvdm_host_wow32_test_failures, mvdm_host_wow32_test_calls, mvdm_host_wow32_test_fail_alloc, mvdm_host_wow32_test_live, mvdm_host_wow32_test_closes, mvdm_host_wow32_test_queries;
static unsigned mvdm_host_wow32_test_driver_calls, mvdm_host_wow32_test_printer_calls, mvdm_host_wow32_test_printer_closes;
static int mvdm_host_wow32_test_open_fail, mvdm_host_wow32_test_query_fail, mvdm_host_wow32_test_empty_list, mvdm_host_wow32_test_wrong_type, mvdm_host_wow32_test_create_fail;
static int mvdm_host_wow32_test_directory_fail, mvdm_host_wow32_test_driver_mode, mvdm_host_wow32_test_printer_mode;
static void *mvdm_host_wow32_test_blocks[16];
static const char mvdm_host_wow32_test_names[]="Zulu\0alpha\0Middle\0";
static void mvdm_host_wow32_test_check(int yes,const char *name) {
    ++mvdm_host_wow32_test_checks; if(!yes){++mvdm_host_wow32_test_failures;printf("FAIL %s\n",name);}
}
static void *mvdm_host_wow32_test_alloc_w(size_t n) {
    unsigned i; void *p;
    if(++mvdm_host_wow32_test_calls==mvdm_host_wow32_test_fail_alloc) return NULL;
    p=malloc(n); if(!p) abort();
    memset(p,0xa5,n);
    for(i=0;i<16;i++) if(!mvdm_host_wow32_test_blocks[i]){mvdm_host_wow32_test_blocks[i]=p;++mvdm_host_wow32_test_live;return p;}
    abort();
}
static void mvdm_host_wow32_test_release_w(void *p) {
    unsigned i;
    if(!p){mvdm_host_wow32_test_check(0,"unexpected null release");return;}
    for(i=0;i<16;i++)if(mvdm_host_wow32_test_blocks[i]==p){free(p);mvdm_host_wow32_test_blocks[i]=NULL;--mvdm_host_wow32_test_live;return;}
    mvdm_host_wow32_test_check(0,"foreign/double heap release");
}
static void mvdm_host_wow32_test_reset(void) {
    unsigned i;
    for(i=0;i<16;i++)if(mvdm_host_wow32_test_blocks[i])mvdm_host_wow32_test_release_w(mvdm_host_wow32_test_blocks[i]);
    mvdm_host_wow32_test_calls=mvdm_host_wow32_test_fail_alloc=mvdm_host_wow32_test_closes=mvdm_host_wow32_test_queries=0;
    mvdm_host_wow32_test_driver_calls=mvdm_host_wow32_test_printer_calls=mvdm_host_wow32_test_printer_closes=0;
    mvdm_host_wow32_test_open_fail=mvdm_host_wow32_test_query_fail=mvdm_host_wow32_test_empty_list=mvdm_host_wow32_test_wrong_type=mvdm_host_wow32_test_create_fail=0;
    mvdm_host_wow32_test_directory_fail=mvdm_host_wow32_test_driver_mode=mvdm_host_wow32_test_printer_mode=0;
}
static LONG mvdm_host_wow32_test_reg_open(HKEY a,LPCSTR b,DWORD c,REGSAM d,PHKEY out) {
    (void)a;(void)b;(void)c;(void)d;
    if(mvdm_host_wow32_test_open_fail)return ERROR_FILE_NOT_FOUND;
    *out=(HKEY)7;return 0;
}
static LONG mvdm_host_wow32_test_reg_query(HKEY a,LPCSTR b,LPDWORD c,LPDWORD type,LPBYTE data,LPDWORD bytes) {
    DWORD size=mvdm_host_wow32_test_empty_list?2:sizeof(mvdm_host_wow32_test_names);
    (void)a;(void)b;(void)c;
    if(++mvdm_host_wow32_test_queries==(unsigned)mvdm_host_wow32_test_query_fail)return ERROR_ACCESS_DENIED;
    *type=mvdm_host_wow32_test_wrong_type?REG_SZ:REG_MULTI_SZ;
    if(data){if(mvdm_host_wow32_test_empty_list)memset(data,0,2);else memcpy(data,mvdm_host_wow32_test_names,size);}
    *bytes=size;return 0;
}
static LONG mvdm_host_wow32_test_reg_close(HKEY key){mvdm_host_wow32_test_check(key==(HKEY)7||key==(HKEY)8,"owned key close");++mvdm_host_wow32_test_closes;return 0;}
static LONG mvdm_host_wow32_test_reg_create(HKEY a,LPCSTR b,PHKEY out){(void)a;(void)b;if(mvdm_host_wow32_test_create_fail)return 5;*out=(HKEY)8;return 0;}
static LONG mvdm_host_wow32_test_reg_set(HKEY a,LPCSTR b,DWORD c,DWORD d,const BYTE *p,DWORD n){(void)a;(void)b;(void)c;(void)d;(void)p;(void)n;return 0;}
typedef struct { char *name; ULONG (*lpfn)(); } DLLENTRYPOINTS;
enum { WOW_ClosePrinter=8,WOW_GetPrinterDriverDirectory=11,WOW_AddPrinter,
       WOW_AddPrinterDriver,WOW_AddPortEx,WOW_SPOOLERAPI_COUNT };
static DLLENTRYPOINTS spoolerapis[WOW_SPOOLERAPI_COUNT];
static ULONG mvdm_host_wow32_test_directory(LPSTR a,LPSTR b,DWORD level,LPSTR out,DWORD cap,LPDWORD needed){
    (void)a;(void)b;(void)level;(void)cap;*needed=4;strcpy(out,"X:\\");return !mvdm_host_wow32_test_directory_fail;
}
static ULONG mvdm_host_wow32_test_add_driver(LPSTR a,DWORD b,DRIVER_INFO_2 *info){
    (void)a;(void)b;mvdm_host_wow32_test_check(info->cVersion==1&&info->pConfigFile!=NULL,"driver arguments");++mvdm_host_wow32_test_driver_calls;
    SetLastError(mvdm_host_wow32_test_driver_mode==1?ERROR_PRINTER_DRIVER_ALREADY_INSTALLED:ERROR_ACCESS_DENIED);
    return mvdm_host_wow32_test_driver_mode==0;
}
static ULONG mvdm_host_wow32_test_add_printer(LPSTR a,DWORD b,PRINTER_INFO_2 *info){
    (void)a;(void)b;mvdm_host_wow32_test_check(!strcmp(info->pPortName,"NULL"),"original NULL port");++mvdm_host_wow32_test_printer_calls;
    SetLastError(mvdm_host_wow32_test_printer_mode==1?ERROR_PRINTER_ALREADY_EXISTS:ERROR_ACCESS_DENIED);
    return mvdm_host_wow32_test_printer_mode==0?19:0;
}
static ULONG mvdm_host_wow32_test_close_printer(HANDLE h){mvdm_host_wow32_test_check(h==(HANDLE)19,"owned printer close");++mvdm_host_wow32_test_printer_closes;return TRUE;}
static ULONG mvdm_host_wow32_test_add_port(){return TRUE;}
static BOOL mvdm_host_wow32_test_load_apis(char *a,DLLENTRYPOINTS *b,int n){(void)a;(void)b;(void)n;return FALSE;}
static BOOL mvdm_host_wow32_test_copy_file(LPCSTR a,LPCSTR b,BOOL c){(void)a;(void)b;(void)c;return TRUE;}
static int mvdm_host_wow32_test_load_string(HINSTANCE a,UINT b,LPSTR s,int n){(void)a;(void)b;(void)n;strcpy(s,"Local Port");return 10;}
static PSZ mvdm_host_wow32_test_duplicate(PSZ s){size_t n=strlen(s)+1;PSZ p=mvdm_host_wow32_test_alloc_w(n);if(p)memcpy(p,s,n);return p;}
static HANDLE hmodWOW32;
static PSZ pszSystemDirectory="X:\\fixture";
#define WOWFAX_DLL_NAME_A "WOWFAX.DLL"
#define WOWFAXUI_DLL_NAME_A "WOWFAXUI.DLL"
#define iszWowFaxLocalPort 1
#define LOGDEBUG(a,b) ((void)0)
#define malloc_w mvdm_host_wow32_test_alloc_w
#define free_w mvdm_host_wow32_test_release_w
#undef RegOpenKeyEx
#undef RegQueryValueEx
#undef RegCreateKey
#undef RegSetValueEx
#undef CopyFile
#undef LoadString
#define RegOpenKeyEx mvdm_host_wow32_test_reg_open
#define RegQueryValueEx mvdm_host_wow32_test_reg_query
#define RegCloseKey mvdm_host_wow32_test_reg_close
#define RegCreateKey mvdm_host_wow32_test_reg_create
#define RegSetValueEx mvdm_host_wow32_test_reg_set
#define LoadLibraryAndGetProcAddresses mvdm_host_wow32_test_load_apis
#define CopyFile mvdm_host_wow32_test_copy_file
#define LoadString mvdm_host_wow32_test_load_string
#define StrDup mvdm_host_wow32_test_duplicate
/* Preserve exact source, including original assignment-in-condition idioms. */
#define WOW32_stricmp _stricmp
static UINT uNumSupFaxDrv;
static LPSTR *SupFaxDrv;
/* A successful wait on the caller does not convey the worker last error. */
static BOOL WINAPI mvdm_host_wow32_test_close_worker(HANDLE worker) {
    BOOL ok=CloseHandle(worker);
    SetLastError(ERROR_PRINTER_DRIVER_ALREADY_INSTALLED);
    return ok;
}
#define CloseHandle mvdm_host_wow32_test_close_worker
#include "fax_exact.h"
#undef CloseHandle
static void mvdm_host_wow32_test_list_case(int which) {
    UINT count=99; LPSTR *list=NULL; DWORD exception=0;
    mvdm_host_wow32_test_reset();
    switch(which){case 1:mvdm_host_wow32_test_open_fail=1;break;case 2:mvdm_host_wow32_test_query_fail=1;break;
      case 3:mvdm_host_wow32_test_wrong_type=1;break;case 4:mvdm_host_wow32_test_fail_alloc=1;break;
      case 5:mvdm_host_wow32_test_query_fail=2;break;case 6:mvdm_host_wow32_test_empty_list=1;break;case 7:mvdm_host_wow32_test_fail_alloc=2;break;}
    __try { list=GetSupportedFaxDrivers(&count); }
    __except(EXCEPTION_EXECUTE_HANDLER){exception=GetExceptionCode();}
    mvdm_host_wow32_test_check(!exception,"list no access violation");
    SupFaxDrv=list;uNumSupFaxDrv=count;
    if(which==0){
      mvdm_host_wow32_test_check(count==3&&list,"three supported drivers");
      mvdm_host_wow32_test_check(IsFaxPrinterSupportedDevice("Middle"),"known fax driver");
      mvdm_host_wow32_test_check(!IsFaxPrinterSupportedDevice("NotListed"),"missing fax driver");
      if(list&&count==3)mvdm_host_wow32_test_check(!strcmp(list[0],"alpha")&&!strcmp(list[1],"Middle")&&!strcmp(list[2],"Zulu"),"original sorted names");
      mvdm_host_wow32_test_check(mvdm_host_wow32_test_live==2,"array retains its backing MULTI_SZ");
    }else{
      /* A failed pointer-array allocation can leave a nonzero element count.
       * The actual consumer must reject the null list before reading it. */
      if(which!=7)mvdm_host_wow32_test_check(!count,"no names counted");
      mvdm_host_wow32_test_check(!IsFaxPrinterSupportedDevice("alpha"),"failed list is not consumed");
      mvdm_host_wow32_test_check(mvdm_host_wow32_test_calls==(which<=3?0u:which==7?2u:1u),"allocation failure stage");
      mvdm_host_wow32_test_check(list==NULL,"empty/failure pointer null");
      mvdm_host_wow32_test_check(mvdm_host_wow32_test_live==0,"empty/failure heap retired");
    }
    mvdm_host_wow32_test_check(mvdm_host_wow32_test_closes==(which==1?0u:1u),"list key retired");
}
int main(void){
    int i,d,p;BOOL result;
    spoolerapis[WOW_GetPrinterDriverDirectory].lpfn=(ULONG(*)())mvdm_host_wow32_test_directory;
    spoolerapis[WOW_AddPrinterDriver].lpfn=(ULONG(*)())mvdm_host_wow32_test_add_driver;
    spoolerapis[WOW_AddPrinter].lpfn=(ULONG(*)())mvdm_host_wow32_test_add_printer;
    spoolerapis[WOW_ClosePrinter].lpfn=(ULONG(*)())mvdm_host_wow32_test_close_printer;
    spoolerapis[WOW_AddPortEx].lpfn=(ULONG(*)())mvdm_host_wow32_test_add_port;
    for(i=0;i<8;i++)mvdm_host_wow32_test_list_case(i);
    for(d=0;d<3;d++)for(p=0;p<3;p++){
      mvdm_host_wow32_test_reset();mvdm_host_wow32_test_driver_mode=d;mvdm_host_wow32_test_printer_mode=p;
      result=InstallWowFaxPrinter("devices","Fax","driver,port");
      mvdm_host_wow32_test_check(result==(d!=2&&p!=2),"installation result");
      mvdm_host_wow32_test_check(mvdm_host_wow32_test_driver_calls==1&&mvdm_host_wow32_test_printer_calls==(d==2?0u:1u),"installation ordering");
      mvdm_host_wow32_test_check(mvdm_host_wow32_test_printer_closes==(d!=2&&p==0?1u:0u),"successful printer retired");
      mvdm_host_wow32_test_check(mvdm_host_wow32_test_live==0&&mvdm_host_wow32_test_closes==2,"installer heap and keys retired");
    }
    for(i=0;i<4;i++){
      mvdm_host_wow32_test_reset();mvdm_host_wow32_test_open_fail=i==0;mvdm_host_wow32_test_create_fail=i==1;mvdm_host_wow32_test_directory_fail=i==2;
      if(i==3)spoolerapis[WOW_GetPrinterDriverDirectory].lpfn=NULL;
      mvdm_host_wow32_test_check(!InstallWowFaxPrinter("devices","Fax","driver,port"),"early install failure");
      mvdm_host_wow32_test_check(!mvdm_host_wow32_test_driver_calls&&!mvdm_host_wow32_test_printer_calls&&!mvdm_host_wow32_test_live,"early failure no spool mutation");
      mvdm_host_wow32_test_check(mvdm_host_wow32_test_closes==(i==0?0u:i==1?1u:2u),"early failure keys retired");
    }
    mvdm_host_wow32_test_reset();printf("WOW_FAX_FAILURE checks=%u failures=%u\n",mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures);
    return mvdm_host_wow32_test_failures?1:0;
}
