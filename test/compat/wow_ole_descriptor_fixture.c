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
#include "../../src/compat/wow_ole_descriptor.c"
#define check(x) do { if (!(x)) {printf("FAIL %d %s\n",__LINE__,#x); exit(1);} } while (0)
static LDT_ENTRY t[3], *table=t;
LDT_ENTRY **_imp__ExpLdt=&table;
static BYTE block[3][20000];
static DWORD sizes[3];
static int locked[3],failed,freed,valid,negative;
static void segment(int i,DWORD n){
    t[i].LimitLow=(WORD)(n-1);
    t[i].HighWord.Bits.Type=0x12;
    t[i].HighWord.Bits.Pres=1;
    sizes[i]=n;
}
DWORD WINAPI WOWGlobalLockSize16(WORD h,PDWORD n){
    if(h!=1) return 0;
    locked[1]++;
    if(n)*n=sizes[1];
    return MAKELONG(0,15);
}
DWORD WINAPI WOWGlobalLock16(WORD h){ return WOWGlobalLockSize16(h,NULL); }
BOOL WINAPI WOWGlobalUnlock16(WORD h){ check(locked[h]==1);locked[h]--;return TRUE; }
DWORD WINAPI WOWGlobalAllocLock16(WORD flags,DWORD n,WORD *h){
    check(flags==GMEM_MOVEABLE && n<=sizeof(block[2]) && !locked[2]);
    if(failed==1)return 0;
    *h=2;locked[2]++;segment(2,n);
    if(failed==2)t[2].LimitLow=3;
    if(failed==3)t[2].HighWord.Bits.Type=0x10;
    return MAKELONG(0,23);
}
WORD WINAPI WOWGlobalUnlockFree16(DWORD vp){
    check(HIWORD(vp)==23); WOWGlobalUnlock16(2);freed++;return 0;
}
void *WINAPI WOWGetVDMPointer(DWORD vp,DWORD n,BOOL pm){
    DWORD i=HIWORD(vp)>>3;
    check(pm && i>0 && i<3 && locked[i] && LOWORD(vp)+n<=sizeof(block[1]));
    return block[i]+LOWORD(vp);
}
#define cv wow_ole_convert_descriptor
#define GUEST ((HANDLE)1)
static void roundtrip(UINT mask,BOOL reverse,const char *name){
    OBJECTDESCRIPTOR *p=(void*)block[1],*host,*back;
    UINT cp=AreFileApisANSI()?CP_ACP:CP_OEMCP;
    DWORD len=(DWORD)strlen(name)+1,a=(mask&1)?len:0,b=(mask&2)?7:0;
    WCHAR expected[40];
    int units=MultiByteToWideChar(cp,0,name,-1,expected,40);
    HGLOBAL h;
    check(units>0);
    memset(block,0,sizeof(block)); segment(1,128);
    p->cbSize=128;p->dwDrawAspect=1;p->sizel.cx=100;p->sizel.cy=200;
    p->clsid.Data1=123;p->dwStatus=42;p->pointl.x=-3;
    if(a){p->dwFullUserTypeName=reverse?90:52;memcpy(block[1]+p->dwFullUserTypeName,name,a);}
    if(b){p->dwSrcOfCopy=reverse?52:(a?52+a+1:52);memcpy(block[1]+p->dwSrcOfCopy,"source",7);}
    h=cv(GUEST,1);check(h && !locked[1]);
    host=GlobalLock(h);check(host && !memcmp((BYTE*)host+4,block[1]+4,40));
    if(units<(int)len)printf("dbcs guest bytes=%u unicode units=%d host size=%lu offset=%lu\n",(unsigned)len,units,host->cbSize,host->dwSrcOfCopy);
    check(host->cbSize==52+2*(a+b) && host->dwFullUserTypeName==(a?52u:0u));
    check(host->dwSrcOfCopy==(b?52+2*a:0));
    if(a)check(!wcscmp((WCHAR*)((BYTE*)host+52),expected));
    if(b)check(!wcscmp((WCHAR*)((BYTE*)host+host->dwSrcOfCopy),L"source"));
    GlobalUnlock(h);
    check(cv(h,0)==(HANDLE)2 && !locked[2] && !(GlobalFlags(h)&GMEM_LOCKCOUNT));
    back=(void*)block[2];a=a?(DWORD)units:0;
    if(units<(int)len)printf("back size=%lu offset=%lu\n",back->cbSize,back->dwSrcOfCopy);
    check(back->cbSize==52+2*(a+b) && back->dwFullUserTypeName==(a?52u:0u));
    check(back->dwSrcOfCopy==(b?52+2*a:0) && !memcmp(block[2]+4,block[1]+4,40));
    if(a)check(!strcmp((char*)back+52,name));
    if(b)check(!strcmp((char*)back+back->dwSrcOfCopy,"source"));
    check(!GlobalFree(h));valid++;
}
static void reject(void){
    check(!cv(GUEST,1) && !locked[1]); negative++;
}
static void failures(void){
    int start=freed;
    HGLOBAL h;OBJECTDESCRIPTOR *p=(void*)block[1],*q;
    segment(1,51);reject();
    segment(1,80);t[1].LimitLow=50;reject();
    segment(1,80);t[1].HighWord.Bits.Type=0x18;reject();
    segment(1,80);p->dwFullUserTypeName=80;reject();
    p->dwFullUserTypeName=0xffffffffu;reject();
    p->dwFullUserTypeName=52;memset(block[1]+52,'Z',28);reject();
    segment(1,52+4097);memset(block[1]+52,'X',4096);block[1][52+4096]=0;reject();
    block[1][52+4095]=0; p->dwSrcOfCopy=0;
    h=cv(GUEST,1);check(h && !locked[1]);
    for(failed=1;failed<=3;failed++){
        check(!cv(h,0) && !locked[2] && !(GlobalFlags(h)&GMEM_LOCKCOUNT));negative++;
    }
    check(freed==start+2);failed=0;
    q=GlobalLock(h);q->dwSrcOfCopy=(DWORD)GlobalSize(h);GlobalUnlock(h);
    check(!cv(h,0)&& !(GlobalFlags(h)&GMEM_LOCKCOUNT));negative++;
    check(!GlobalFree(h));
}
int __cdecl main(void){
    unsigned i,j;
    printf("ACP %u OEM %u\n",GetACP(),GetOEMCP());
    for(j=0;j<2;j++){
        if(j) SetFileApisToOEM();
        for(i=0;i<4;i++){
            roundtrip(i,0,"T478");roundtrip(i,1,"T478");roundtrip(i,0,"");
        }
    }
    SetFileApisToANSI();
    roundtrip(3,0,"\xd6\xd0");
    roundtrip(3,1,"\xd6\xd0");
    {
        HGLOBAL h=GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,64);
        OBJECTDESCRIPTOR *p=GlobalLock(h);
        int before=freed;
        p->cbSize=64;
        p->dwFullUserTypeName=52;
        memcpy((BYTE*)p+52,L"\x4e2d\x6587",6);
        GlobalUnlock(h);
        SetFileApisToOEM();
        check(!cv(h,0) && !locked[2] && freed==before+1 && !(GlobalFlags(h)&GMEM_LOCKCOUNT));
        SetFileApisToANSI();
        check(!GlobalFree(h));negative++;
    }
    printf("forced 936 both orders and 65001 rollback passed\n");
    check(!cv(NULL,0)&&!cv(NULL,1)&&!cv(GUEST,2));negative+=3;
    failures();
    printf("PASS valid=%d negative=%d guest_free=%d\n",valid,negative,freed);
    return 0;
}
