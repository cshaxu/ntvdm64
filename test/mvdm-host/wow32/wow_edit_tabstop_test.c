#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define FASTCALL __stdcall
typedef WORD HAND16,HWND16,HMENU16,HDC16,HTASK16,HMIDIIN16,HMIDIOUT16,HWAVEIN16,HWAVEOUT16;
typedef DWORD VPVOID,VPINT16,VPSZ,VPPROC,VPRECT16; typedef VPVOID *PVPVOID; typedef SHORT INT16; typedef WORD *PWORD16;
typedef struct {DWORD dwStyle;HINSTANCE hInstance;} WW,*PWW;
#include "tabstop_object_types.h"
extern void __stdcall UnThunkEMMsg16(LPMSGPARAMEX);
extern DWORD WordBreakProc16;
extern int mvdm_host_wow32_test_seam_free_count;
extern void *mvdm_host_wow32_test_seam_expected_free;
EDITWORDBREAKPROCA W32WordBreakProc;
static int mvdm_host_wow32_test_callbacks;
BOOL __stdcall CallBack16(DWORD r,void *p,DWORD f,void *o) { (void)r;(void)p;(void)f;(void)o; mvdm_host_wow32_test_callbacks++; return FALSE; }
static int mvdm_host_wow32_test_run_edit(char **args) {
 MSGPARAMEX x; int count, heap, result, expected_free, cached; void *buffer;
 mvdm_host_wow32_test_callbacks=0;
 mvdm_host_wow32_test_seam_free_count=0;
 count=atoi(args[0]); heap=atoi(args[1]); result=atoi(args[2]);cached=atoi(args[3]);
 WordBreakProc16=cached?0x12345678:0;W32WordBreakProc=(EDITWORDBREAKPROCA)(ULONG_PTR)0x11112222;
 ZeroMemory(&x,sizeof(x)); x.uMsg=EM_SETTABSTOPS; x.Parm16.WndProc.wParam=(WORD)count; x.lReturn=result;
 buffer=heap?HeapAlloc(GetProcessHeap(),0,256):(void*)x.MsgBuffer;
 if(!buffer)return 3;
 x.lParam=(LONG)(ULONG_PTR)buffer; expected_free=(count>0 && heap); mvdm_host_wow32_test_seam_expected_free=expected_free?buffer:NULL;
 UnThunkEMMsg16(&x);
 printf("count=%d heap=%d result=%d free=%d callbacks=%d ret=%ld proc=%p word16=%08lx\n",count,heap,result,mvdm_host_wow32_test_seam_free_count,mvdm_host_wow32_test_callbacks,x.lReturn,W32WordBreakProc,WordBreakProc16);
 if(!expected_free && heap && !HeapFree(GetProcessHeap(),0,buffer))return 4;
 return mvdm_host_wow32_test_seam_free_count==expected_free && mvdm_host_wow32_test_callbacks==0 && x.lReturn==result && (ULONG_PTR)W32WordBreakProc==0x11112222 && WordBreakProc16==(cached?0x12345678:0) ? 0:5;
}

int main(int argc, char **argv) {
    return mvdm_host_wow32_test_edit_cases(argc, argv, 4, mvdm_host_wow32_test_run_edit);
}
