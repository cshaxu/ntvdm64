#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "compat/wow/wow_gdi_lifetime_interface.h"
#define FASTCALL __stdcall
#define LOGDEBUG(...)
typedef WORD HAND16;
#include "dib_retirement_types.h"
typedef FINDANDRELEASEDIB16 VDMFRAME,*PVDMFRAME;
#define GETARGPTR(frame,size,out) ((out)=(PFINDANDRELEASEDIB16)(frame))
static PDIBINFO pDibInfoHead;
static int mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures,mvdm_host_wow32_test_restores,mvdm_host_wow32_test_removes;
static BOOL mvdm_host_wow32_test_restore_ok=TRUE;
static WORD mvdm_host_wow32_test_dc_alias, mvdm_host_wow32_test_bitmap_alias;
#define MVDM_HOST_WOW32_TEST_CHECK(x) do{++mvdm_host_wow32_test_checks;if(!(x)){++mvdm_host_wow32_test_failures;printf("FAIL line=%d %s\n",__LINE__,#x);}}while(0)
static ULONG W32RestoreOldDib(PDIBINFO p){MVDM_HOST_WOW32_TEST_CHECK(p==pDibInfoHead);++mvdm_host_wow32_test_restores;return mvdm_host_wow32_test_restore_ok;}
static LONG VdmRemoveVirtualMemory(ULONG a){MVDM_HOST_WOW32_TEST_CHECK(a==0x120000);++mvdm_host_wow32_test_removes;return 0;}
static void free_w(void *p){MVDM_HOST_WOW32_TEST_CHECK(HeapFree(GetProcessHeap(),0,p));}
VOID W32FreeDibInfo(PDIBINFO,PDIBINFO);
BOOL W32FreeDibInfoHandle(PDIBINFO,PDIBINFO);
#include "dib_retirement_exact.h"
static PDIBINFO mvdm_host_wow32_test_create_owner(void) {
    BITMAPINFO bmi={0};void *bits;char name[80];static int serial;
    PDIBINFO p=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*p));
    MVDM_HOST_WOW32_TEST_CHECK(p!=NULL);if(!p)ExitProcess(90);
    p->di_hdc=CreateCompatibleDC(NULL);MVDM_HOST_WOW32_TEST_CHECK(p->di_hdc!=NULL);
    sprintf(name,"dib-retire-%lu-%d.tmp",GetCurrentProcessId(),++serial);
    p->di_hfile=CreateFileA(name,GENERIC_READ|GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_FLAG_DELETE_ON_CLOSE,NULL);
    MVDM_HOST_WOW32_TEST_CHECK(p->di_hfile!=INVALID_HANDLE_VALUE);
    p->di_hsec=CreateFileMappingA(p->di_hfile,NULL,PAGE_READWRITE,0,65536,NULL);MVDM_HOST_WOW32_TEST_CHECK(p->di_hsec!=NULL);
    bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=4;bmi.bmiHeader.biHeight=-4;
    bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;
    p->di_hbm=CreateDIBSection(p->di_hdc,&bmi,DIB_RGB_COLORS,&bits,p->di_hsec,0);MVDM_HOST_WOW32_TEST_CHECK(p->di_hbm&&bits);
    MVDM_HOST_WOW32_TEST_CHECK(SelectObject(p->di_hdc,p->di_hbm)!=NULL);
    mvdm_host_wow32_test_dc_alias=mvdm_wow_gdi_handle_from_native(p->di_hdc);
    mvdm_host_wow32_test_bitmap_alias=mvdm_wow_gdi_handle_from_native(p->di_hbm);
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_dc_alias&&mvdm_host_wow32_test_bitmap_alias);
    p->di_newdib=MapViewOfFile(p->di_hsec,FILE_MAP_WRITE,0,0,65536);MVDM_HOST_WOW32_TEST_CHECK(p->di_newdib!=NULL);
    p->di_newIntelDib=(PVOID)0x120000;p->di_originaldibsel=0x1237;p->di_lockcount=1;
    pDibInfoHead=p;mvdm_host_wow32_test_restores=mvdm_host_wow32_test_removes=0;mvdm_host_wow32_test_restore_ok=TRUE;return p;
}
int main(void) {
    PDIBINFO p;HDC dc;HBITMAP bitmap;DWORD before;VDMFRAME args={0};
    before=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);p=mvdm_host_wow32_test_create_owner();dc=p->di_hdc;bitmap=p->di_hbm;
    MVDM_HOST_WOW32_TEST_CHECK(W32FindAndLockDibInfo(0x1237)==dc&&p->di_lockcount==2);
    MVDM_HOST_WOW32_TEST_CHECK(W32CheckAndFreeDibInfo(dc)&&p->di_lockcount==1&&!mvdm_host_wow32_test_restores&&!mvdm_host_wow32_test_removes);
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_wow_gdi_handle_to_native(mvdm_host_wow32_test_dc_alias)==dc);
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_wow_gdi_handle_to_native(mvdm_host_wow32_test_bitmap_alias)==bitmap);
    MVDM_HOST_WOW32_TEST_CHECK(W32CheckAndFreeDibInfo(dc)&&!pDibInfoHead&&mvdm_host_wow32_test_restores==1&&mvdm_host_wow32_test_removes==1);
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_wow_gdi_handle_to_native(mvdm_host_wow32_test_dc_alias)==INVALID_HANDLE_VALUE);
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_wow_gdi_handle_to_native(mvdm_host_wow32_test_bitmap_alias)==INVALID_HANDLE_VALUE);
    MVDM_HOST_WOW32_TEST_CHECK(GdiFlush());MVDM_HOST_WOW32_TEST_CHECK(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==before);
    if(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)>before)DeleteObject(bitmap);
    p=mvdm_host_wow32_test_create_owner();bitmap=p->di_hbm;args.hdib=0x1236;args.wFunId=1;
    MVDM_HOST_WOW32_TEST_CHECK(WK32FindAndReleaseDib(&args)&&!pDibInfoHead&&mvdm_host_wow32_test_restores==1&&mvdm_host_wow32_test_removes==1);
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_wow_gdi_handle_to_native(mvdm_host_wow32_test_dc_alias)==INVALID_HANDLE_VALUE);
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_wow_gdi_handle_to_native(mvdm_host_wow32_test_bitmap_alias)==INVALID_HANDLE_VALUE);
    MVDM_HOST_WOW32_TEST_CHECK(GdiFlush());MVDM_HOST_WOW32_TEST_CHECK(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==before);
    if(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)>before)DeleteObject(bitmap);
    p=mvdm_host_wow32_test_create_owner();bitmap=p->di_hbm;mvdm_host_wow32_test_restore_ok=FALSE;
    MVDM_HOST_WOW32_TEST_CHECK(!W32CheckAndFreeDibInfo(p->di_hdc)&&pDibInfoHead==p&&p->di_lockcount==0&&mvdm_host_wow32_test_restores==1&&!mvdm_host_wow32_test_removes);
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_wow_gdi_handle_to_native(mvdm_host_wow32_test_dc_alias)==p->di_hdc);
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_wow_gdi_handle_to_native(mvdm_host_wow32_test_bitmap_alias)==bitmap);
    printf("ORIGINAL failed-restore lockcount=%lu node-retained=1\n",p->di_lockcount);
    mvdm_host_wow32_test_restore_ok=TRUE;MVDM_HOST_WOW32_TEST_CHECK(W32FreeDibInfoHandle(p,NULL)); /* fixture retirement, not production retry */
    if(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)>before)DeleteObject(bitmap);
    p=mvdm_host_wow32_test_create_owner();bitmap=p->di_hbm;MVDM_HOST_WOW32_TEST_CHECK(W32FindAndLockDibInfo(0x1237)==p->di_hdc);
    MVDM_HOST_WOW32_TEST_CHECK(!WK32FindAndReleaseDib(&args)&&p->di_lockcount==1&&!mvdm_host_wow32_test_restores&&!mvdm_host_wow32_test_removes);
    printf("ORIGINAL nested-find-release lockcount=%lu result=0\n",p->di_lockcount);
    MVDM_HOST_WOW32_TEST_CHECK(W32FreeDibInfoHandle(p,NULL));
    if(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)>before)DeleteObject(bitmap);
    MVDM_HOST_WOW32_TEST_CHECK(!pDibInfoHead);MVDM_HOST_WOW32_TEST_CHECK(GdiFlush());MVDM_HOST_WOW32_TEST_CHECK(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==before);
    printf("DIB_RETIREMENT checks=%d failures=%d\n",mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures);return mvdm_host_wow32_test_failures?1:0;
}
