#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#define FASTCALL __stdcall
typedef WORD HAND16,HWND16,HMENU16,HDC16,HTASK16,HMIDIIN16,HMIDIOUT16,HWAVEIN16,HWAVEOUT16;
typedef DWORD VPVOID,VPINT16,VPSZ,VPPROC,VPRECT16; typedef VPVOID *PVPVOID; typedef SHORT INT16; typedef WORD *PWORD16;
typedef struct {DWORD dwStyle;HINSTANCE hInstance;} WW,*PWW;
#include "tabstop_object_types.h"
extern void __stdcall UnThunkEMMsg16(LPMSGPARAMEX);
extern DWORD WordBreakProc16;
EDITWORDBREAKPROCA W32WordBreakProc;
static int mvdm_host_wow32_test_callbacks,mvdm_host_wow32_test_callback_success;
static DWORD mvdm_host_wow32_test_callback_reason; static SHORT mvdm_host_wow32_test_callback_ordinal;
/* XP WOW.H and WOWUSR.H define RET_SUBCLASSPROC and FUN_WOWWORDBREAKPROC. */
enum { MVDM_HOST_WOW32_TEST_EXPECTED_CALLBACK_REASON = 27, MVDM_HOST_WOW32_TEST_EXPECTED_CALLBACK_ORDINAL = 537 };
BOOL __stdcall CallBack16(DWORD r,void *p,DWORD f,void *o) {
 PARM16 *parm=p; (void)f;(void)o; mvdm_host_wow32_test_callbacks++;mvdm_host_wow32_test_callback_reason=r;mvdm_host_wow32_test_callback_ordinal=parm->SubClassProc.iOrdinal;
 if(mvdm_host_wow32_test_callback_success) WordBreakProc16=0x12345678; /* controlled guest side effect */
 return mvdm_host_wow32_test_callback_success;
}
static int mvdm_host_wow32_test_run_edit(char **args) {
 MSGPARAMEX x; DWORD input=0,ret=0,initial16=0,expected16=0,expected32=0x11112222; int cb=0;
 mvdm_host_wow32_test_callbacks=mvdm_host_wow32_test_callback_success=0;
 mvdm_host_wow32_test_callback_reason=mvdm_host_wow32_test_callback_ordinal=0;
 ZeroMemory(&x,sizeof(x)); x.uMsg=EM_GETWORDBREAKPROC;
 if(!strcmp(args[0],"zero")) { initial16=expected16=0x56789abc; }
 /* Encoded selector/offset inputs from the XP WOWUSERP.H two-bit ABI. */
 else if(!strcmp(args[0],"guest-ldt")) { input=0xc0010077;ret=0x00070077; }
 else if(!strcmp(args[0],"guest-high")) { input=0xc0050077;ret=0x80070077; }
 else if(!strcmp(args[0],"native-fail")) { input=ret=0x00123456;expected32=expected16=input;cb=1; }
 else if(!strcmp(args[0],"native-success")) { input=ret=0x00123456;expected32=input;expected16=0x12345678;mvdm_host_wow32_test_callback_success=1;cb=1; }
 else if(!strcmp(args[0],"native-cached")) { input=0x00123456;initial16=ret=expected16=0x56789abc; }
 else return 3;
 x.lReturn=(LONG)input; WordBreakProc16=initial16; W32WordBreakProc=(EDITWORDBREAKPROCA)(ULONG_PTR)0x11112222;
 UnThunkEMMsg16(&x);
 printf("%s ret=%08lx word16=%08lx word32=%08lx callbacks=%d reason=%lu ordinal=%d\n",args[0],(DWORD)x.lReturn,WordBreakProc16,(DWORD)(ULONG_PTR)W32WordBreakProc,mvdm_host_wow32_test_callbacks,mvdm_host_wow32_test_callback_reason,mvdm_host_wow32_test_callback_ordinal);
 return (DWORD)x.lReturn==ret && WordBreakProc16==expected16 && (DWORD)(ULONG_PTR)W32WordBreakProc==expected32 && mvdm_host_wow32_test_callbacks==cb && (!cb || (mvdm_host_wow32_test_callback_reason==MVDM_HOST_WOW32_TEST_EXPECTED_CALLBACK_REASON && mvdm_host_wow32_test_callback_ordinal==MVDM_HOST_WOW32_TEST_EXPECTED_CALLBACK_ORDINAL))?0:4;
}

int main(int argc, char **argv) {
    return mvdm_host_wow32_test_edit_cases(argc, argv, 1, mvdm_host_wow32_test_run_edit);
}
