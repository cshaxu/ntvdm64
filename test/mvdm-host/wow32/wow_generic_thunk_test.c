#include "precomp.h"
#include <stdio.h>
DWORD __stdcall WK32ICallProc32MakeCall(DWORD, DWORD, DWORD *);
PVOID FASTCALL GetPModeVDMPointerAssert(DWORD a){return (PVOID)a;}
BOOL UpdateDosCurrentDirectory(UDCDFUNC d){(void)d;return TRUE;}
#include "generic-call-exact.inc"
__declspec(noinline) DWORD __stdcall mvdm_host_wow32_test_zero(void){return 0xAA;}
__declspec(noinline) DWORD __cdecl mvdm_host_wow32_test_one(DWORD a){return a+1;}
__declspec(noinline) DWORD __stdcall mvdm_host_wow32_test_three_std(DWORD a,DWORD b,DWORD c){return a+2*b+3*c;}
__declspec(noinline) DWORD __cdecl mvdm_host_wow32_test_three_cdecl(DWORD a,DWORD b,DWORD c){return a+2*b+3*c;}
__declspec(noinline) DWORD __cdecl mvdm_host_wow32_test_many(DWORD a0, DWORD a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5, DWORD a6, DWORD a7, DWORD a8, DWORD a9, DWORD a10, DWORD a11, DWORD a12, DWORD a13, DWORD a14, DWORD a15, DWORD a16, DWORD a17, DWORD a18, DWORD a19, DWORD a20, DWORD a21, DWORD a22, DWORD a23, DWORD a24, DWORD a25, DWORD a26, DWORD a27, DWORD a28, DWORD a29, DWORD a30, DWORD a31){return a0+2*a15+3*a31;}
__declspec(noinline) DWORD __cdecl mvdm_host_wow32_test_except_target(void){RaiseException(0xE4730001,0,0,NULL);return 0;}
static unsigned mvdm_host_wow32_test_errors;
static DWORD mvdm_host_wow32_test_invoke(DWORD target,DWORD n,DWORD flags,BOOL reverse) {
 union {DWORD align; BYTE bytes[sizeof(VDMFRAME)+sizeof(ICALLPROC32W16)+32*sizeof(DWORD)];} storage;
 PVDMFRAME frame=(PVDMFRAME)storage.bytes; PICALLPROC32W16 a=(PICALLPROC32W16)&frame->bArgs; DWORD *v=(DWORD*)&a->p1; unsigned i;
 ZeroMemory(&storage,sizeof(storage));a->cParams=n|flags;a->lpProcAddress=target;
 for(i=0;i<n;i++)v[i]=reverse?n-i:i+1;
 return WK32ICallProc32W(frame);
}
static void mvdm_host_wow32_test_run(const char*name,DWORD target,DWORD n,DWORD flags,BOOL reverse,DWORD expected){DWORD before,after,result;
 __asm mov before,esp
 result=mvdm_host_wow32_test_invoke(target,n,flags,reverse);
 __asm mov after,esp
 if(result!=expected||before!=after){++mvdm_host_wow32_test_errors;printf("FAIL %s result=%lu expected=%lu delta=%ld\n",name,result,expected,(long)after-(long)before);}else printf("PASS %s result=%lu\n",name,result);
}
int __cdecl main(void){int caught=0;DWORD flags[] = {0,0x40000000u,0x80000000u,0xC0000000u};unsigned i;
 mvdm_host_wow32_test_run("zero",(DWORD)mvdm_host_wow32_test_zero,0,0,TRUE,0xAA);
 mvdm_host_wow32_test_run("one",(DWORD)mvdm_host_wow32_test_one,1,0,TRUE,2);
 for(i=0;i<4;i++){BOOL reverse=(flags[i]&0x40000000u)==0;mvdm_host_wow32_test_run("three-stdcall",(DWORD)mvdm_host_wow32_test_three_std,3,flags[i],reverse,14);mvdm_host_wow32_test_run("three-cdecl",(DWORD)mvdm_host_wow32_test_three_cdecl,3,flags[i],reverse,14);}
 mvdm_host_wow32_test_run("32-cdecl",(DWORD)mvdm_host_wow32_test_many,32,0xC0000000u,FALSE,129);
 __try{(void)mvdm_host_wow32_test_invoke((DWORD)mvdm_host_wow32_test_except_target,0,0,FALSE);}__except(GetExceptionCode()==0xE4730001?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=1;}
 if(!caught){++mvdm_host_wow32_test_errors;puts("FAIL exception");}else puts("PASS exception propagated");
 printf("errors=%u\n",mvdm_host_wow32_test_errors);return mvdm_host_wow32_test_errors?1:0;
}
