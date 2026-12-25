#include <windows.h>
#include <oleidl.h>
#include <wownt32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Keep the host locale intact. Exercise DBCS input and UTF-8 overflow
 * with the real conversion APIs and a controlled Win16 heap. */
#undef CP_ACP
#undef CP_OEMCP
#define CP_ACP 936
#define CP_OEMCP 65001
#include "../../../src/compat/wow/wow_ole_descriptor.c"
#define COMPAT_WOW_TEST_CHECK(x) do { if (!(x)) {printf("FAIL %d %s\n",__LINE__,#x); exit(1);} } while (0)
static LDT_ENTRY compat_wow_test_t[3], *compat_wow_test_table=compat_wow_test_t;
LDT_ENTRY **_imp__ExpLdt=&compat_wow_test_table;
static BYTE compat_wow_test_block[3][20000];
static DWORD compat_wow_test_sizes[3];
static int compat_wow_test_locked[3],compat_wow_test_failed,compat_wow_test_freed,compat_wow_test_valid,compat_wow_test_negative;
static void compat_wow_test_segment(int i,DWORD n){
    compat_wow_test_t[i].LimitLow=(WORD)(n-1);
    compat_wow_test_t[i].HighWord.Bits.Type=0x12;
    compat_wow_test_t[i].HighWord.Bits.Pres=1;
    compat_wow_test_sizes[i]=n;
}
DWORD WINAPI WOWGlobalLockSize16(WORD h,PDWORD n){
    if(h!=1) return 0;
    compat_wow_test_locked[1]++;
    if(n)*n=compat_wow_test_sizes[1];
    return MAKELONG(0,15);
}
DWORD WINAPI WOWGlobalLock16(WORD h){ return WOWGlobalLockSize16(h,NULL); }
BOOL WINAPI WOWGlobalUnlock16(WORD h){ COMPAT_WOW_TEST_CHECK(compat_wow_test_locked[h]==1);compat_wow_test_locked[h]--;return TRUE; }
DWORD WINAPI WOWGlobalAllocLock16(WORD flags,DWORD n,WORD *h){
    COMPAT_WOW_TEST_CHECK(flags==GMEM_MOVEABLE && n<=sizeof(compat_wow_test_block[2]) && !compat_wow_test_locked[2]);
    if(compat_wow_test_failed==1)return 0;
    *h=2;compat_wow_test_locked[2]++;compat_wow_test_segment(2,n);
    if(compat_wow_test_failed==2)compat_wow_test_t[2].LimitLow=3;
    if(compat_wow_test_failed==3)compat_wow_test_t[2].HighWord.Bits.Type=0x10;
    return MAKELONG(0,23);
}
WORD WINAPI WOWGlobalUnlockFree16(DWORD vp){
    COMPAT_WOW_TEST_CHECK(HIWORD(vp)==23); WOWGlobalUnlock16(2);compat_wow_test_freed++;return 0;
}
void *WINAPI WOWGetVDMPointer(DWORD vp,DWORD n,BOOL pm){
    DWORD i=HIWORD(vp)>>3;
    COMPAT_WOW_TEST_CHECK(pm && i>0 && i<3 && compat_wow_test_locked[i] && LOWORD(vp)+n<=sizeof(compat_wow_test_block[1]));
    return compat_wow_test_block[i]+LOWORD(vp);
}
#define COMPAT_WOW_TEST_CV wow_ole_convert_descriptor
#define COMPAT_WOW_TEST_GUEST ((HANDLE)1)
static void compat_wow_test_roundtrip(UINT mask,BOOL reverse,const char *name){
    OBJECTDESCRIPTOR *p=(void*)compat_wow_test_block[1],*host,*back;
    UINT cp=AreFileApisANSI()?CP_ACP:CP_OEMCP;
    DWORD len=(DWORD)strlen(name)+1,a=(mask&1)?len:0,b=(mask&2)?7:0;
    WCHAR expected[40];
    int units=MultiByteToWideChar(cp,0,name,-1,expected,40);
    HGLOBAL h;
    COMPAT_WOW_TEST_CHECK(units>0);
    memset(compat_wow_test_block,0,sizeof(compat_wow_test_block)); compat_wow_test_segment(1,128);
    p->cbSize=128;p->dwDrawAspect=1;p->sizel.cx=100;p->sizel.cy=200;
    p->clsid.Data1=123;p->dwStatus=42;p->pointl.x=-3;
    if(a){p->dwFullUserTypeName=reverse?90:52;memcpy(compat_wow_test_block[1]+p->dwFullUserTypeName,name,a);}
    if(b){p->dwSrcOfCopy=reverse?52:(a?52+a+1:52);memcpy(compat_wow_test_block[1]+p->dwSrcOfCopy,"source",7);}
    h=COMPAT_WOW_TEST_CV(COMPAT_WOW_TEST_GUEST,1);COMPAT_WOW_TEST_CHECK(h && !compat_wow_test_locked[1]);
    host=GlobalLock(h);COMPAT_WOW_TEST_CHECK(host && !memcmp((BYTE*)host+4,compat_wow_test_block[1]+4,40));
    if(units<(int)len)printf("dbcs guest bytes=%u unicode units=%d host size=%lu offset=%lu\n",(unsigned)len,units,host->cbSize,host->dwSrcOfCopy);
    COMPAT_WOW_TEST_CHECK(host->cbSize==52+2*(a+b) && host->dwFullUserTypeName==(a?52u:0u));
    COMPAT_WOW_TEST_CHECK(host->dwSrcOfCopy==(b?52+2*a:0));
    if(a)COMPAT_WOW_TEST_CHECK(!wcscmp((WCHAR*)((BYTE*)host+52),expected));
    if(b)COMPAT_WOW_TEST_CHECK(!wcscmp((WCHAR*)((BYTE*)host+host->dwSrcOfCopy),L"source"));
    GlobalUnlock(h);
    COMPAT_WOW_TEST_CHECK(COMPAT_WOW_TEST_CV(h,0)==(HANDLE)2 && !compat_wow_test_locked[2] && !(GlobalFlags(h)&GMEM_LOCKCOUNT));
    back=(void*)compat_wow_test_block[2];a=a?(DWORD)units:0;
    if(units<(int)len)printf("back size=%lu offset=%lu\n",back->cbSize,back->dwSrcOfCopy);
    COMPAT_WOW_TEST_CHECK(back->cbSize==52+2*(a+b) && back->dwFullUserTypeName==(a?52u:0u));
    COMPAT_WOW_TEST_CHECK(back->dwSrcOfCopy==(b?52+2*a:0) && !memcmp(compat_wow_test_block[2]+4,compat_wow_test_block[1]+4,40));
    if(a)COMPAT_WOW_TEST_CHECK(!strcmp((char*)back+52,name));
    if(b)COMPAT_WOW_TEST_CHECK(!strcmp((char*)back+back->dwSrcOfCopy,"source"));
    COMPAT_WOW_TEST_CHECK(!GlobalFree(h));compat_wow_test_valid++;
}
static void compat_wow_test_reject(void){
    COMPAT_WOW_TEST_CHECK(!COMPAT_WOW_TEST_CV(COMPAT_WOW_TEST_GUEST,1) && !compat_wow_test_locked[1]); compat_wow_test_negative++;
}
static void compat_wow_test_failures(void){
    int start=compat_wow_test_freed;
    HGLOBAL h;OBJECTDESCRIPTOR *p=(void*)compat_wow_test_block[1],*q;
    compat_wow_test_segment(1,51);compat_wow_test_reject();
    compat_wow_test_segment(1,80);compat_wow_test_t[1].LimitLow=50;compat_wow_test_reject();
    compat_wow_test_segment(1,80);compat_wow_test_t[1].HighWord.Bits.Type=0x18;compat_wow_test_reject();
    compat_wow_test_segment(1,80);p->dwFullUserTypeName=80;compat_wow_test_reject();
    p->dwFullUserTypeName=0xffffffffu;compat_wow_test_reject();
    p->dwFullUserTypeName=52;memset(compat_wow_test_block[1]+52,'Z',28);compat_wow_test_reject();
    compat_wow_test_segment(1,52+4097);memset(compat_wow_test_block[1]+52,'X',4096);compat_wow_test_block[1][52+4096]=0;compat_wow_test_reject();
    compat_wow_test_block[1][52+4095]=0; p->dwSrcOfCopy=0;
    h=COMPAT_WOW_TEST_CV(COMPAT_WOW_TEST_GUEST,1);COMPAT_WOW_TEST_CHECK(h && !compat_wow_test_locked[1]);
    for(compat_wow_test_failed=1;compat_wow_test_failed<=3;compat_wow_test_failed++){
        COMPAT_WOW_TEST_CHECK(!COMPAT_WOW_TEST_CV(h,0) && !compat_wow_test_locked[2] && !(GlobalFlags(h)&GMEM_LOCKCOUNT));compat_wow_test_negative++;
    }
    COMPAT_WOW_TEST_CHECK(compat_wow_test_freed==start+2);compat_wow_test_failed=0;
    q=GlobalLock(h);q->dwSrcOfCopy=(DWORD)GlobalSize(h);GlobalUnlock(h);
    COMPAT_WOW_TEST_CHECK(!COMPAT_WOW_TEST_CV(h,0)&& !(GlobalFlags(h)&GMEM_LOCKCOUNT));compat_wow_test_negative++;
    COMPAT_WOW_TEST_CHECK(!GlobalFree(h));
}
int __cdecl main(void){
    unsigned i,j;
    printf("ACP %u OEM %u\n",GetACP(),GetOEMCP());
    for(j=0;j<2;j++){
        if(j) SetFileApisToOEM();
        for(i=0;i<4;i++){
            compat_wow_test_roundtrip(i,0,"T478");compat_wow_test_roundtrip(i,1,"T478");compat_wow_test_roundtrip(i,0,"");
        }
    }
    SetFileApisToANSI();
    compat_wow_test_roundtrip(3,0,"\xd6\xd0");
    compat_wow_test_roundtrip(3,1,"\xd6\xd0");
    {
        HGLOBAL h=GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,64);
        OBJECTDESCRIPTOR *p=GlobalLock(h);
        int before=compat_wow_test_freed;
        p->cbSize=64;
        p->dwFullUserTypeName=52;
        memcpy((BYTE*)p+52,L"\x4e2d\x6587",6);
        GlobalUnlock(h);
        SetFileApisToOEM();
        COMPAT_WOW_TEST_CHECK(!COMPAT_WOW_TEST_CV(h,0) && !compat_wow_test_locked[2] && compat_wow_test_freed==before+1 && !(GlobalFlags(h)&GMEM_LOCKCOUNT));
        SetFileApisToANSI();
        COMPAT_WOW_TEST_CHECK(!GlobalFree(h));compat_wow_test_negative++;
    }
    printf("forced 936 both orders and 65001 rollback passed\n");
    COMPAT_WOW_TEST_CHECK(!COMPAT_WOW_TEST_CV(NULL,0)&&!COMPAT_WOW_TEST_CV(NULL,1)&&!COMPAT_WOW_TEST_CV(COMPAT_WOW_TEST_GUEST,2));compat_wow_test_negative+=3;
    compat_wow_test_failures();
    printf("PASS valid=%d negative=%d guest_free=%d\n",compat_wow_test_valid,compat_wow_test_negative,compat_wow_test_freed);
    return 0;
}
