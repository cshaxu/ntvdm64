/* Exact entry prefixes through the DLL-load decision only; not a full
 * thunk/driver emulator. Native API calls after this boundary never run. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winspool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef DWORD VPVOID,VPDEVMODE31;
typedef struct {DWORD f1,f2,f3,f4,f5,f6,f7,f8;} mvdm_host_wow32_test_args;
typedef mvdm_host_wow32_test_args DEVICEMODE16,*PDEVICEMODE16,EXTDEVICEMODE16,*PEXTDEVICEMODE16;
typedef mvdm_host_wow32_test_args DEVICECAPABILITIES16,*PDEVICECAPABILITIES16,GETENVIRONMENT16,*PGETENVIRONMENT16;
typedef struct {mvdm_host_wow32_test_args args;} VDMFRAME,*PVDMFRAME;
typedef struct {char *name;ULONG (*lpfn)();} DLLENTRYPOINTS;
static DLLENTRYPOINTS spoolerapis[15];
enum {WOW_EXTDEVICEMODE,WOW_DEVICEMODE,WOW_DEVICECAPABILITIES,WOW_SPOOLERAPI_COUNT=15};
static unsigned mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures,mvdm_host_wow32_test_allocs,mvdm_host_wow32_test_live,mvdm_host_wow32_test_fail_at,mvdm_host_wow32_test_loads;
static void *mvdm_host_wow32_test_blocks[8];
static size_t mvdm_host_wow32_test_sizes[8];
static void mvdm_host_wow32_test_check(int ok,const char *name){++mvdm_host_wow32_test_checks;if(!ok){++mvdm_host_wow32_test_failures;printf("FAIL %s\n",name);}}
static void *mvdm_host_wow32_test_allocate(size_t n){unsigned i;void *p;if(++mvdm_host_wow32_test_allocs==mvdm_host_wow32_test_fail_at)return NULL;p=malloc(n);if(!p)abort();for(i=0;i<8;i++)if(!mvdm_host_wow32_test_blocks[i]){mvdm_host_wow32_test_blocks[i]=p;mvdm_host_wow32_test_sizes[i]=n;++mvdm_host_wow32_test_live;return p;}abort();}
static void mvdm_host_wow32_test_release(void *p){unsigned i;if(!p)return;for(i=0;i<8;i++)if(mvdm_host_wow32_test_blocks[i]==p){free(p);mvdm_host_wow32_test_blocks[i]=NULL;--mvdm_host_wow32_test_live;return;}mvdm_host_wow32_test_check(0,"owned free");}
static BOOL mvdm_host_wow32_test_load_apis(char *name,DLLENTRYPOINTS *table,int count){
    unsigned i;mvdm_host_wow32_test_check(!strcmp(name,"WINSPOOL.DRV")&&table==spoolerapis&&count==15,"original loader boundary");
    for(i=0;i<8;i++)if(mvdm_host_wow32_test_blocks[i]&&mvdm_host_wow32_test_sizes[i]==sizeof("fixture"))mvdm_host_wow32_test_check(!strcmp(mvdm_host_wow32_test_blocks[i],"fixture"),"copied guest string before callback");
    ++mvdm_host_wow32_test_loads;return FALSE;
}
#define FASTCALL __fastcall
#define GETARGPTR(frame,size,arg) ((void)(size),(arg)=&(frame)->args)
#define FREEARGPTR(arg) ((void)(arg))
#define GETPSZPTR(v,p) ((p)=(PSZ)(v))
#define FREEPSZPTR(p) ((void)(p))
#define FETCHDWORD(v) (v)
#define FETCHWORD(v) ((WORD)(v))
#define HWND32(v) ((HWND)(v))
static char *mvdm_host_wow32_test_copy_guest(DWORD value){const char *s=(const char *)value;size_t n=strlen(s)+1;char *p=mvdm_host_wow32_test_allocate(n);if(p)memcpy(p,s,n);return p;}
#define malloc_w_strcpy_vp16to32(v,a,b) mvdm_host_wow32_test_copy_guest(v)
#define malloc_w mvdm_host_wow32_test_allocate
#define free_w mvdm_host_wow32_test_release
#define LoadLibraryAndGetProcAddresses mvdm_host_wow32_test_load_apis
#define RETURN(v) return (v)
#include "loader_prefixes.h"
int main(void){
    ULONG (__fastcall *entry[])(PVDMFRAME)={WG32DeviceMode,WG32ExtDeviceMode,WG32DeviceCapabilities,WG32GetEnvironment};
    const unsigned expected_allocations[]={2,3,2,2};
    unsigned n,k,i;VDMFRAME frame;
    for(n=0;n<4;n++)for(k=0;k<4;k++){
        for(i=0;i<8;i++)((DWORD*)&frame.args)[i]=(DWORD)"fixture";
        mvdm_host_wow32_test_allocs=mvdm_host_wow32_test_loads=0;mvdm_host_wow32_test_fail_at=k;
        mvdm_host_wow32_test_check(entry[n](&frame)==0,"loader failure keeps original zero return");
        mvdm_host_wow32_test_check(mvdm_host_wow32_test_loads==((k&&k<=expected_allocations[n])?0:1)&&!mvdm_host_wow32_test_live,"failed allocation or load releases copied parameters");
        if(!mvdm_host_wow32_test_fail_at)mvdm_host_wow32_test_check(mvdm_host_wow32_test_loads==1,"normal allocation reaches real loader boundary");
        for(i=0;i<8;i++)if(mvdm_host_wow32_test_blocks[i])mvdm_host_wow32_test_release(mvdm_host_wow32_test_blocks[i]);
    }
    printf("WOW_SPOOL_LOADER_FAILURE checks=%u failures=%u\n",mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures);return mvdm_host_wow32_test_failures?1:0;
}
