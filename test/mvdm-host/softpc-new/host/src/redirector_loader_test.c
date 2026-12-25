/* Exercise the exact source-owned loader with native test DLL lifetimes.
 * Only host API failures and guest register storage are test seams. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef ULONG (*MYFARPROC)();
static const char *mvdm_host_host_test_dll_path;
static unsigned mvdm_host_host_test_load_calls, mvdm_host_host_test_proc_calls, mvdm_host_host_test_bad_close_calls, mvdm_host_host_test_fail_export;
static int mvdm_host_host_test_missing_library;
static LONG mvdm_host_host_test_detached;
static USHORT mvdm_host_host_test_guest_ip, mvdm_host_host_test_guest_ax, mvdm_host_host_test_guest_cf;
static unsigned mvdm_host_host_test_failures, mvdm_host_host_test_checks;
#define MVDM_HOST_HOST_TEST_CHECK(x) do { ++mvdm_host_host_test_checks; if(!(x)){++mvdm_host_host_test_failures;printf("FAIL line=%d %s\n",__LINE__,#x);} }while(0)
static HMODULE mvdm_host_host_test_fixture_load(const char *name)
{
    HMODULE module;
    void (__cdecl *configure)(LONG *);
    ++mvdm_host_host_test_load_calls;
    if(strcmp(name,"VDMREDIR")) return NULL;
    module=LoadLibraryA(mvdm_host_host_test_missing_library?"t478_s12_intentionally_absent.dll":mvdm_host_host_test_dll_path);
    if(module) {
        configure=(void (__cdecl *)(LONG *))GetProcAddress(module,"Configure");
        if(!configure){FreeLibrary(module);return NULL;}
        configure(&mvdm_host_host_test_detached);
    }
    return module;
}
static FARPROC WINAPI mvdm_host_host_test_fixture_proc(HMODULE module,LPCSTR name)
{
    ++mvdm_host_host_test_proc_calls;
    if(mvdm_host_host_test_proc_calls==mvdm_host_host_test_fail_export){SetLastError(ERROR_PROC_NOT_FOUND);return NULL;}
    return GetProcAddress(module,name);
}
static BOOL WINAPI mvdm_host_host_test_fixture_close(HANDLE handle)
{
    ++mvdm_host_host_test_bad_close_calls;return CloseHandle(handle);
}
static USHORT getCS(void){return 0;}
static USHORT getIP(void){return mvdm_host_host_test_guest_ip;}
static USHORT getMSW(void){return 0;}
static USHORT getVM(void){return 0;}
static void setIP(USHORT value){mvdm_host_host_test_guest_ip=value;}
static void setCF(USHORT value){mvdm_host_host_test_guest_cf=value;}
static void setAX(USHORT value){mvdm_host_host_test_guest_ax=value;}
static unsigned char *Sim32GetVDMPointer(unsigned long address,int count,int protected_mode)
{static unsigned char service; (void)address;(void)count;(void)protected_mode;return &service;}
#define SEGOFF(s,o) (((unsigned long)(s)<<16)|(o))
#define MSW_PE 1
#define SafeLoadLibrary mvdm_host_host_test_fixture_load
#define GetProcAddress mvdm_host_host_test_fixture_proc
#define CloseHandle mvdm_host_host_test_fixture_close
#include "redirector_loader_selected.inc"
#undef GetProcAddress
#undef CloseHandle
static void mvdm_host_host_test_reset_fixture(void)
{
    HMODULE module=GetModuleHandleA(mvdm_host_host_test_dll_path);
    /* Release the baseline's leaked reference so each characterization is isolated. */
    if(module) FreeLibrary(module);
    hVdmRedir=NULL;VdmRedirLoaded=FALSE;
    VrDispatch=NULL;VrInitialized=DefaultVrInitialized;VrReadNamedPipe=NULL;
    VrWriteNamedPipe=NULL;VrIsNamedPipeName=NULL;VrIsNamedPipeHandle=NULL;
    VrAddOpenNamedPipeInfo=NULL;VrConvertLocalNtPipeName=NULL;VrRemoveOpenNamedPipeInfo=NULL;
    mvdm_host_host_test_load_calls=mvdm_host_host_test_proc_calls=mvdm_host_host_test_bad_close_calls=0;mvdm_host_host_test_fail_export=0;mvdm_host_host_test_missing_library=0;mvdm_host_host_test_detached=0;
}
int main(int argc,char **argv)
{
    unsigned i;
    if(argc!=2)return 2;mvdm_host_host_test_dll_path=argv[1];
    mvdm_host_host_test_reset_fixture();mvdm_host_host_test_missing_library=1;
    MVDM_HOST_HOST_TEST_CHECK(!LoadVdmRedir());MVDM_HOST_HOST_TEST_CHECK(!IsVdmRedirLoaded());MVDM_HOST_HOST_TEST_CHECK(!hVdmRedir);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_load_calls==1 && mvdm_host_host_test_proc_calls==0 && mvdm_host_host_test_bad_close_calls==0);
    for(i=1;i<=9;++i){
        mvdm_host_host_test_reset_fixture();mvdm_host_host_test_fail_export=i;
        MVDM_HOST_HOST_TEST_CHECK(!LoadVdmRedir());MVDM_HOST_HOST_TEST_CHECK(!IsVdmRedirLoaded());
        MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_detached==1);MVDM_HOST_HOST_TEST_CHECK(!GetModuleHandleA(mvdm_host_host_test_dll_path));
        MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_load_calls==1 && mvdm_host_host_test_proc_calls==i && mvdm_host_host_test_bad_close_calls==0);
        mvdm_host_host_test_fail_export=0;
        MVDM_HOST_HOST_TEST_CHECK(LoadVdmRedir());MVDM_HOST_HOST_TEST_CHECK(IsVdmRedirLoaded());
    }
    mvdm_host_host_test_reset_fixture();MVDM_HOST_HOST_TEST_CHECK(LoadVdmRedir());MVDM_HOST_HOST_TEST_CHECK(IsVdmRedirLoaded());MVDM_HOST_HOST_TEST_CHECK(hVdmRedir!=NULL);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_load_calls==1 && mvdm_host_host_test_proc_calls==9 && mvdm_host_host_test_detached==0 && mvdm_host_host_test_bad_close_calls==0);
    MVDM_HOST_HOST_TEST_CHECK(VrDispatch()==0 && VrInitialized()==0 && VrReadNamedPipe()==0 &&
        VrWriteNamedPipe()==0 && VrIsNamedPipeName()==0 && VrIsNamedPipeHandle()==0 &&
        VrAddOpenNamedPipeInfo()==0 && VrConvertLocalNtPipeName()==0 &&
        VrRemoveOpenNamedPipeInfo()==0);
    MVDM_HOST_HOST_TEST_CHECK(LoadVdmRedir());MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_load_calls==1 && mvdm_host_host_test_proc_calls==9);
    mvdm_host_host_test_reset_fixture();mvdm_host_host_test_missing_library=1;mvdm_host_host_test_guest_ip=100;
    MS_bop_7();MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_guest_cf==1 && mvdm_host_host_test_guest_ax==ERROR_INVALID_FUNCTION && mvdm_host_host_test_guest_ip==101);
    MS_bop_7();MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_guest_cf==1 && mvdm_host_host_test_guest_ax==ERROR_INVALID_FUNCTION && mvdm_host_host_test_guest_ip==102);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_load_calls==1 && mvdm_host_host_test_proc_calls==0);
    printf("REDIR_LOADER_RESULT checks=%u failures=%u missing_exports=9 native_unload=1 no_bop_retry=1\n",mvdm_host_host_test_checks,mvdm_host_host_test_failures);
    return mvdm_host_host_test_failures?1:0;
}
