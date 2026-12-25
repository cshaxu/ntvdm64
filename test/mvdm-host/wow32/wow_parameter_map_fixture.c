/* Exact selected original algorithms; only lower memory/window services doubled.
 * This is not real guest, native USER exception or callback-frame acceptance. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#define FASTCALL __fastcall
typedef WORD HAND16,HMEM16,HWND16,HMENU16,HDC16,HTASK16,HMIDIIN16,HMIDIOUT16,HWAVEIN16,HWAVEOUT16;
typedef DWORD VPVOID,VPSZ,VPSTR,VPBYTE,VPRECT16,VPPROC;
#define GlobalLock16 WOWGlobalLockSize16
#define GlobalUnlockFree16 WOWGlobalUnlockFree16
typedef LPSTR LPSZ,PSZ;
typedef struct {DWORD style;} WW,*PWW;
#include "wow_control_messages.inc"
#include "parameter_types.h"
#include "mvdm-host/wow32/wparam.h"
typedef struct _TD *PTD;
#include "compat/xp-abi/wow_message_lifetime.h"
#include "parameter_map_records.h"
/* Address-only out-of-scope families; actual invocation is a fixture failure. */
BOOL FASTCALL WM32Create(LPWM32MSGPARAMEX p){(void)p;ExitProcess(90);}
BOOL FASTCALL WM32MDICreate(LPWM32MSGPARAMEX p){(void)p;ExitProcess(91);}
BOOL FASTCALL WM32SizeClipBoard(LPWM32MSGPARAMEX p){(void)p;ExitProcess(92);}
BOOL FASTCALL WM32WinHelp(LPWM32MSGPARAMEX p){(void)p;ExitProcess(93);}
BOOL WINAPI wow_user_worker_active(void){return TRUE;}
VPVOID WINAPI GlobalLock16(HMEM16 handle,LPDWORD size){(void)handle;(void)size;ExitProcess(94);}
HMEM16 WINAPI GlobalUnlockFree16(VPVOID pointer){(void)pointer;ExitProcess(95);}
typedef struct {DWORD dwWOWCompatFlags;HAND16 htask16;} mvdm_host_wow32_test_task_data;
typedef struct {WORD wTDB;} VDMFRAME,*PVDMFRAME;
typedef struct {WORD TDB_CompatHandle;} mvdm_host_wow32_test_tdb_data,*PTDB;
static mvdm_host_wow32_test_task_data mvdm_host_wow32_test_task={0,0x1234};static mvdm_host_wow32_test_tdb_data mvdm_host_wow32_test_tdb={0x77};static SETWINDOWTEXT16 mvdm_host_wow32_test_arguments;
static WW mvdm_host_wow32_test_words;static char mvdm_host_wow32_test_text[20][32];static unsigned mvdm_host_wow32_test_view_shift,mvdm_host_wow32_test_mode_fault;
static unsigned mvdm_host_wow32_test_failures,mvdm_host_wow32_test_scenarios,mvdm_host_wow32_test_guest_allocations,mvdm_host_wow32_test_guest_frees,mvdm_host_wow32_test_stack_releases,mvdm_host_wow32_test_native_calls,mvdm_host_wow32_test_pin_seen;
static BOOL mvdm_host_wow32_test_fail_map,mvdm_host_wow32_test_fail_guest,mvdm_host_wow32_test_copy_fault,mvdm_host_wow32_test_native_fault,mvdm_host_wow32_test_mutate_arguments,mvdm_host_wow32_test_relocate_text;
static const DWORD mvdm_host_wow32_test_fault_code=0xe04d4150u;
#define MVDM_HOST_WOW32_TEST_KEY_A 0x10001000u
#define MVDM_HOST_WOW32_TEST_KEY_B 0x10002000u
#define CURRENTPTD() (&mvdm_host_wow32_test_task)
#define LOG_ALWAYS 0
#define LOGDEBUG(level,args) ((void)0)
#define WOW32ASSERT(x) ((void)0)
#define WOW32ASSERTMSG(x,s) ((void)0)
#define THUNKMSG TRUE
#define UNTHUNKMSG FALSE
static struct {char bytes[64];unsigned kind;} mvdm_host_wow32_test_guest[32];
static void mvdm_host_wow32_test_expect(BOOL ok,const char *name){if(!ok){++mvdm_host_wow32_test_failures;printf("FAIL %s\n",name);}}
static unsigned mvdm_host_wow32_test_node_count(void){LPPARAMNODE p;unsigned n=0;for(p=gParamMap.pHead;p;p=p->pNext)++n;return n;}
static unsigned mvdm_host_wow32_test_references(DWORD key){LPPARAMNODE p;for(p=gParamMap.pHead;p;p=p->pNext)if(p->dwPtr16==key)return p->dwRefCount;return 0;}
static void *mvdm_host_wow32_test_view(DWORD key){unsigned i;if(key==MVDM_HOST_WOW32_TEST_KEY_A || key==MVDM_HOST_WOW32_TEST_KEY_B)return mvdm_host_wow32_test_text[mvdm_host_wow32_test_view_shift];for(i=0;i<32;++i)if(key==0x20000000u+i*0x1000u && mvdm_host_wow32_test_guest[i].kind)return mvdm_host_wow32_test_guest[i].bytes;return NULL;}
static void *GetPModeVDMPointer(DWORD key,DWORD ignored){
 unsigned mode=mvdm_host_wow32_test_mode_fault;(void)ignored;
 if(mode==1){SetLastError(0x7341);return NULL;}
 if(mode==2){SetLastError(0x7342);RaiseException(mvdm_host_wow32_test_fault_code,0,0,NULL);}
 if(mode==3){DWORD borrowed;mvdm_host_wow32_test_mode_fault=0;mvdm_host_wow32_test_pin_seen=mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A);borrowed=GetParam16((DWORD)mvdm_host_wow32_test_text[0]);if(borrowed)DeleteParamMap(borrowed,PARAM_16,NULL);}
 if(mode==4 || mode==5){
  /* A nested callback retires the caller's previous reference during refresh. */
  mvdm_host_wow32_test_mode_fault=0;
  DeleteParamMap(MVDM_HOST_WOW32_TEST_KEY_A,PARAM_16,NULL);
  if(mode==4)return NULL;
 }
 return mvdm_host_wow32_test_view(key);
}
static void *malloc_w(DWORD bytes){return HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,bytes);}
static void free_w(void *p){if(p)HeapFree(GetProcessHeap(),0,p);}
#define CacheBlockAllocate original_CacheBlockAllocate
#include "parameter_cache.h"
#undef CacheBlockAllocate
LPVOID CacheBlockAllocate(PBLKCACHE cache,DWORD bytes){return mvdm_host_wow32_test_fail_map ? NULL : original_CacheBlockAllocate(cache,bytes);}
static VPVOID mvdm_host_wow32_test_allocate_guest(unsigned bytes,unsigned kind){unsigned i;if(mvdm_host_wow32_test_fail_guest)return 0;mvdm_host_wow32_test_expect(bytes<=64,"bounded fixture allocation");if(bytes>64)return 0;for(i=0;i<32;++i)if(!mvdm_host_wow32_test_guest[i].kind){mvdm_host_wow32_test_guest[i].kind=kind;++mvdm_host_wow32_test_guest_allocations;return 0x20000000u+i*0x1000u;}return 0;}
static VPVOID FASTCALL malloc16(UINT bytes){return mvdm_host_wow32_test_allocate_guest(bytes,1);}
static VPVOID FASTCALL stackalloc16(UINT bytes){return mvdm_host_wow32_test_allocate_guest(bytes,2);}
static BOOL FASTCALL free16(VPVOID key){unsigned i;for(i=0;i<32;++i)if(key==0x20000000u+i*0x1000u && mvdm_host_wow32_test_guest[i].kind==1){mvdm_host_wow32_test_guest[i].kind=0;++mvdm_host_wow32_test_guest_frees;return TRUE;}mvdm_host_wow32_test_expect(FALSE,"no foreign/double guest free");return FALSE;}
/* XP release ABI takes (vp,cb). This fixture counts release sites; the actual
 * callback-stack cursor is covered by the message-transaction fixture. */
#define stackfree16(key,bytes) ((void)(key),(void)(bytes),++mvdm_host_wow32_test_stack_releases)
static unsigned mvdm_host_wow32_test_heap_owned(void){unsigned i,n=0;for(i=0;i<32;++i)if(mvdm_host_wow32_test_guest[i].kind==1)++n;return n;}
static void putstr16(VPSZ key,LPSZ source,INT bytes){if(mvdm_host_wow32_test_copy_fault){SetLastError(0x7351);RaiseException(mvdm_host_wow32_test_fault_code,0,0,NULL);}memcpy(mvdm_host_wow32_test_view(key),source,(size_t)bytes);}
static void putrect16(VPRECT16 key,LPRECT rectangle){(void)key;(void)rectangle;}
#define GETPSZPTR(key,p) ((p)=(key) ? mvdm_host_wow32_test_view((DWORD)(key)) : NULL)
#define FREEPSZPTR(p) /* Original selected macro is empty. */
#define GETVDMPTR(key,n,p) ((void)(n),(p)=mvdm_host_wow32_test_view((DWORD)(key)))
#define FREEVDMPTR(p) ((void)(p))
#define FETCHDWORD(v) ((DWORD)(v))
#define GETARGPTR(frame,n,p) ((void)(frame),(void)(n),(p)=&mvdm_host_wow32_test_arguments)
#define FREEARGPTR(p) ((void)(p))
#define HWND32(v) ((HWND)(ULONG_PTR)(WORD)(v))
#define SEGPTR(seg,off) ((void)(seg),(void)(off),&mvdm_host_wow32_test_tdb)
#define RETURN(v) return (v)
static BOOL mvdm_host_wow32_test_fixture_settext(HANDLE window,PSZ value){
 unsigned i;(void)window;mvdm_host_wow32_test_expect(value==mvdm_host_wow32_test_text[0] || !value,"native original text argument");++mvdm_host_wow32_test_native_calls;
 if(mvdm_host_wow32_test_mutate_arguments)mvdm_host_wow32_test_arguments.f2=MVDM_HOST_WOW32_TEST_KEY_B;
 if(mvdm_host_wow32_test_relocate_text)for(i=1;i<20;++i){mvdm_host_wow32_test_view_shift=i;mvdm_host_wow32_test_expect(ParamMapUpdateNode((DWORD)mvdm_host_wow32_test_text[i-1],PARAM_32,NULL)==mvdm_host_wow32_test_text[i],"nested text view relocation");}
 if(mvdm_host_wow32_test_native_fault){SetLastError(0x7361);RaiseException(mvdm_host_wow32_test_fault_code,0,0,NULL);}return TRUE;
}
#undef SetWindowText
#define SetWindowText mvdm_host_wow32_test_fixture_settext
BOOL FASTCALL WM32SetText(LPWM32MSGPARAMEX);
BOOL FASTCALL WM32CBDir(LPWM32MSGPARAMEX);
VOID FASTCALL UnThunkWMMsg16(LPMSGPARAMEX);
VOID FASTCALL UnThunkCBMsg16(LPMSGPARAMEX);
/* COPYDATA itself is exercised by retained exact/real groups, not this model. */
static BOOL FASTCALL WM32CopyData(LPWM32MSGPARAMEX value){value->dwParam=0;return TRUE;}
#include "parameter_exact.h"
static void mvdm_host_wow32_test_reset(void){mvdm_host_wow32_test_mode_fault=0;mvdm_host_wow32_test_fail_map=mvdm_host_wow32_test_fail_guest=mvdm_host_wow32_test_copy_fault=mvdm_host_wow32_test_native_fault=mvdm_host_wow32_test_mutate_arguments=mvdm_host_wow32_test_relocate_text=FALSE;FreeParamMap(0x1234);FreeParamMap(0x5678);mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_node_count(),"all test task nodes retire");mvdm_host_wow32_test_task.htask16=0x1234;mvdm_host_wow32_test_task.dwWOWCompatFlags=0;mvdm_host_wow32_test_view_shift=0;memset(mvdm_host_wow32_test_guest,0,sizeof(mvdm_host_wow32_test_guest));mvdm_host_wow32_test_guest_allocations=mvdm_host_wow32_test_guest_frees=mvdm_host_wow32_test_stack_releases=mvdm_host_wow32_test_native_calls=mvdm_host_wow32_test_pin_seen=0;}
static MSGPARAMEX mvdm_host_wow32_test_reverse(UINT message,DWORD key){MSGPARAMEX v;ZeroMemory(&v,sizeof(v));v.Parm16.WndProc.wMsg=(WORD)message;v.Parm16.WndProc.lParam=key;v.lParam=(LONG)key;v.uMsg=message;v.pww=&mvdm_host_wow32_test_words;v.lpfnUnThunk16=message==WM_USER+5 ? UnThunkCBMsg16 : UnThunkWMMsg16;return v;}
static BOOL mvdm_host_wow32_test_reverse_start(LPMSGPARAMEX v){return v->lpfnUnThunk16==UnThunkCBMsg16 ? ThunkCBMsg16(v) : ThunkWMMsg16(v);}
static WM32MSGPARAMEX mvdm_host_wow32_test_forward(UINT message){WM32MSGPARAMEX v;ZeroMemory(&v,sizeof(v));v.fThunk=TRUE;v.uMsg=message;v.lParam=(LONG)mvdm_host_wow32_test_text[0];v.lpfnM32=message==CB_DIR ? WM32CBDir : WM32SetText;return v;}
static LONG mvdm_host_wow32_test_caught(DWORD code){return code==mvdm_host_wow32_test_fault_code ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;}
static void mvdm_host_wow32_test_map_cases(void){
 FINDPARAM found;unsigned i;BOOL trapped;DWORD before;WM32MSGPARAMEX empty;
 mvdm_host_wow32_test_reset();++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(!AddParamMap(0,0) && !mvdm_host_wow32_test_node_count(),"NULL_PAIR");
 mvdm_host_wow32_test_reset();AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_mode_fault=1;++mvdm_host_wow32_test_scenarios;empty=mvdm_host_wow32_test_forward(WM_SETTEXT);empty.lParam=0;mvdm_host_wow32_test_expect(WM32SetText(&empty) && !empty.Parm16.WndProc.lParam && mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1,"NULL_CALLER_LOOKUP");
 mvdm_host_wow32_test_reset();AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_mode_fault=1;++mvdm_host_wow32_test_scenarios;
 mvdm_host_wow32_test_expect(!AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A) && mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1 && gParamMap.pHead->dwPtr32==(DWORD)mvdm_host_wow32_test_text[0] && !gParamMap.pHead->nAliasCount,"UPDATE_FALSE_ROLLBACK");
 mvdm_host_wow32_test_reset();AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_mode_fault=2;trapped=FALSE;++mvdm_host_wow32_test_scenarios;
 __try{AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);}__except(mvdm_host_wow32_test_caught(GetExceptionCode())){trapped=TRUE;}
 mvdm_host_wow32_test_expect(trapped && mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1 && GetLastError()==0x7342,"UPDATE_SEH_ROLLBACK");
 mvdm_host_wow32_test_reset();AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_mode_fault=3;++mvdm_host_wow32_test_scenarios;
 mvdm_host_wow32_test_expect(AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A)!=NULL && mvdm_host_wow32_test_pin_seen>=2 && mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==2,"pin survives nested refresh borrow");DeleteParamMap(MVDM_HOST_WOW32_TEST_KEY_A,PARAM_16,NULL);
 mvdm_host_wow32_test_reset();AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_mode_fault=4;++mvdm_host_wow32_test_scenarios;
 mvdm_host_wow32_test_expect(!AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A) && !mvdm_host_wow32_test_node_count(),"RETIRE_DURING_FAILURE");
 mvdm_host_wow32_test_reset();AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_mode_fault=5;++mvdm_host_wow32_test_scenarios;
 mvdm_host_wow32_test_expect(AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A)==mvdm_host_wow32_test_text[0] && mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1,"RETIRE_DURING_SUCCESS");
 DeleteParamMap(MVDM_HOST_WOW32_TEST_KEY_A,PARAM_16,NULL);
 mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_node_count(),"last refresh owner released");
 mvdm_host_wow32_test_reset();AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);++mvdm_host_wow32_test_scenarios;
 for(i=1;i<20;++i){mvdm_host_wow32_test_view_shift=i;mvdm_host_wow32_test_expect(ParamMapUpdateNode((DWORD)mvdm_host_wow32_test_text[i-1],PARAM_32,NULL)==mvdm_host_wow32_test_text[i],"original pointer relocation");}
 mvdm_host_wow32_test_expect(gParamMap.pHead->nAliasCount==16 && gParamMap.pHead->rgdwAlias[0]==(DWORD)mvdm_host_wow32_test_text[18],"original bounded alias policy");
 before=mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_expect(GetParam16((DWORD)mvdm_host_wow32_test_text[19])==MVDM_HOST_WOW32_TEST_KEY_A && mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==before+1,"current native pointer borrow");DeleteParamMap(MVDM_HOST_WOW32_TEST_KEY_A,PARAM_16,NULL);
 mvdm_host_wow32_test_expect(FindParamMap(&found,(DWORD)mvdm_host_wow32_test_text[18],PARAM_32)==MVDM_HOST_WOW32_TEST_KEY_A,"retained original alias lookup");
 mvdm_host_wow32_test_reset();AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_task.htask16=0x5678;AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_B);++mvdm_host_wow32_test_scenarios;FreeParamMap(0x1234);mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A) && mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_B)==1,"task purge preserves other owner");
}
static void mvdm_host_wow32_test_reverse_cases(void){
 unsigned combo;MSGPARAMEX v;WM32MSGPARAMEX borrowed;
 for(combo=0;combo<2;++combo){
  mvdm_host_wow32_test_reset();mvdm_host_wow32_test_task.dwWOWCompatFlags=WOWCF_NOCBDIRTHUNK;AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_fail_map=TRUE;v=mvdm_host_wow32_test_reverse(combo ? WM_USER+5 : WM_SETTEXT,MVDM_HOST_WOW32_TEST_KEY_B);++mvdm_host_wow32_test_scenarios;
  mvdm_host_wow32_test_expect(mvdm_host_wow32_test_reverse_start(&v),"optional map keeps original direct view");v.lpfnUnThunk16(&v);
  mvdm_host_wow32_test_expect(mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1 && !mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_B),combo ? "REVERSE_CB_OPTIONAL" : "REVERSE_TEXT_OPTIONAL");
  mvdm_host_wow32_test_reset();mvdm_host_wow32_test_task.dwWOWCompatFlags=WOWCF_NOCBDIRTHUNK;v=mvdm_host_wow32_test_reverse(combo ? WM_USER+5 : WM_SETTEXT,MVDM_HOST_WOW32_TEST_KEY_A);++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(mvdm_host_wow32_test_reverse_start(&v),"reverse normal construction");
  SetLastError(0x7371);wow_message_unwind16(&v);mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_node_count() && GetLastError()==0x7371,combo ? "REVERSE_CB_ABORT" : "REVERSE_TEXT_ABORT");
  mvdm_host_wow32_test_reset();mvdm_host_wow32_test_task.dwWOWCompatFlags=WOWCF_NOCBDIRTHUNK;v=mvdm_host_wow32_test_reverse(combo ? WM_USER+5 : WM_SETTEXT,MVDM_HOST_WOW32_TEST_KEY_A);++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(mvdm_host_wow32_test_reverse_start(&v),"nested reverse construction");
  borrowed=mvdm_host_wow32_test_forward(combo ? CB_DIR : WM_SETTEXT);mvdm_host_wow32_test_expect(borrowed.lpfnM32(&borrowed) && borrowed.Parm16.WndProc.lParam==MVDM_HOST_WOW32_TEST_KEY_A && mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==2,"same original guest pointer returned");
  borrowed.fThunk=FALSE;borrowed.lpfnM32(&borrowed);wow_message_unwind32(&borrowed);mvdm_host_wow32_test_expect(mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1,"inner borrow released once");
  v.lpfnUnThunk16(&v);wow_message_unwind16(&v);mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_node_count(),"normal plus finalizer exactly once");
 }
 mvdm_host_wow32_test_reset();v=mvdm_host_wow32_test_reverse(WM_USER+5,0);mvdm_host_wow32_test_task.dwWOWCompatFlags=WOWCF_NOCBDIRTHUNK;++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(mvdm_host_wow32_test_reverse_start(&v),"NULL CB_DIR unchanged");v.lpfnUnThunk16(&v);wow_message_unwind16(&v);mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_node_count(),"NULL CB_DIR no node");
}
static void mvdm_host_wow32_test_forward_cases(void){
 unsigned combo,stack;WM32MSGPARAMEX v;BOOL trapped;
 for(combo=0;combo<2;++combo){
  mvdm_host_wow32_test_reset();mvdm_host_wow32_test_task.dwWOWCompatFlags=WOWCF_NOCBDIRTHUNK;AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);v=mvdm_host_wow32_test_forward(combo ? CB_DIR : WM_SETTEXT);++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(v.lpfnM32(&v),"borrow constructor");
  wow_message_unwind32(&v);mvdm_host_wow32_test_expect(mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1 && !mvdm_host_wow32_test_heap_owned(),combo ? "FORWARD_CB_ABORT" : "FORWARD_TEXT_ABORT");
  mvdm_host_wow32_test_reset();mvdm_host_wow32_test_task.dwWOWCompatFlags=WOWCF_NOCBDIRTHUNK;AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);
  mvdm_host_wow32_test_task.htask16=0x5678;v=mvdm_host_wow32_test_forward(combo ? CB_DIR : WM_SETTEXT);++mvdm_host_wow32_test_scenarios;
  mvdm_host_wow32_test_expect(v.lpfnM32(&v) && mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==2,"borrow before owner exits");
  FreeParamMap(0x1234);wow_message_unwind32(&v);wow_message_unwind32(&v);
  mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_node_count() && !mvdm_host_wow32_test_guest_frees,"no free of retired borrower");
  mvdm_host_wow32_test_reset();mvdm_host_wow32_test_task.dwWOWCompatFlags=WOWCF_NOCBDIRTHUNK;AddParamMap((DWORD)mvdm_host_wow32_test_text[1],MVDM_HOST_WOW32_TEST_KEY_A);
  v=mvdm_host_wow32_test_forward(combo ? CB_DIR : WM_SETTEXT);v.Parm16.WndProc.lParam=v.lParam;
  mvdm_host_wow32_test_mode_fault=2;trapped=FALSE;++mvdm_host_wow32_test_scenarios;
  __try{__try{v.lpfnM32(&v);}__finally{wow_message_unwind32(&v);}}
  __except(mvdm_host_wow32_test_caught(GetExceptionCode())){trapped=TRUE;}
  mvdm_host_wow32_test_expect(trapped && mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1 && !mvdm_host_wow32_test_guest_frees,"lookup fault keeps caller pointer");
  mvdm_host_wow32_test_reset();mvdm_host_wow32_test_fail_guest=TRUE;v=mvdm_host_wow32_test_forward(combo ? CB_DIR : WM_SETTEXT);++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(!v.lpfnM32(&v),"guest fallback allocation rejects failure");wow_message_unwind32(&v);mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_heap_owned() && !mvdm_host_wow32_test_node_count(),"failed fallback owns nothing");
 }
 for(stack=0;stack<2;++stack){
  mvdm_host_wow32_test_reset();mvdm_host_wow32_test_task.dwWOWCompatFlags=stack ? WOWCF_DSBASEDSTRINGPOINTERS : 0;v=mvdm_host_wow32_test_forward(WM_SETTEXT);mvdm_host_wow32_test_copy_fault=TRUE;trapped=FALSE;++mvdm_host_wow32_test_scenarios;
  __try{__try{WM32SetText(&v);}__finally{wow_message_unwind32(&v);}}__except(mvdm_host_wow32_test_caught(GetExceptionCode())){trapped=TRUE;}
  mvdm_host_wow32_test_expect(trapped && !mvdm_host_wow32_test_heap_owned() && (stack ? mvdm_host_wow32_test_stack_releases==1 : mvdm_host_wow32_test_guest_frees==1) && GetLastError()==0x7351,stack ? "STACK_COPY_ABORT" : "HEAP_COPY_ABORT");
 }
 mvdm_host_wow32_test_reset();v=mvdm_host_wow32_test_forward(CB_DIR);++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(WM32CBDir(&v),"CB_DIR heap fallback");wow_message_unwind32(&v);mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_heap_owned() && mvdm_host_wow32_test_guest_frees==1,"CB_DIR fallback abort release");
}
static void mvdm_host_wow32_test_api_cases(void){
 VDMFRAME frame={0};BOOL trapped;
 mvdm_host_wow32_test_reset();AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_arguments.f1=1;mvdm_host_wow32_test_arguments.f2=MVDM_HOST_WOW32_TEST_KEY_B;mvdm_host_wow32_test_fail_map=TRUE;++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(WU32SetWindowText(&frame)==0 && mvdm_host_wow32_test_native_calls==1 && mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1,"API_OPTIONAL");
 mvdm_host_wow32_test_reset();AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_arguments.f1=1;mvdm_host_wow32_test_arguments.f2=MVDM_HOST_WOW32_TEST_KEY_A;mvdm_host_wow32_test_mode_fault=1;++mvdm_host_wow32_test_scenarios;
 mvdm_host_wow32_test_expect(WU32SetWindowText(&frame)==0 && mvdm_host_wow32_test_native_calls==1 && mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1,"failed nested map update leaves original reference");
 mvdm_host_wow32_test_reset();mvdm_host_wow32_test_arguments.f1=1;mvdm_host_wow32_test_arguments.f2=MVDM_HOST_WOW32_TEST_KEY_A;mvdm_host_wow32_test_native_fault=TRUE;trapped=FALSE;++mvdm_host_wow32_test_scenarios;
 __try{WU32SetWindowText(&frame);}__except(mvdm_host_wow32_test_caught(GetExceptionCode())){trapped=TRUE;}
 mvdm_host_wow32_test_expect(trapped && !mvdm_host_wow32_test_node_count() && GetLastError()==0x7361,"API_ABORT");
 mvdm_host_wow32_test_reset();mvdm_host_wow32_test_arguments.f1=1;mvdm_host_wow32_test_arguments.f2=MVDM_HOST_WOW32_TEST_KEY_A;mvdm_host_wow32_test_mutate_arguments=TRUE;++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(WU32SetWindowText(&frame)==0 && !mvdm_host_wow32_test_node_count() && mvdm_host_wow32_test_arguments.f2==MVDM_HOST_WOW32_TEST_KEY_B,"API cleanup uses captured guest key");
 mvdm_host_wow32_test_reset();mvdm_host_wow32_test_arguments.f1=1;mvdm_host_wow32_test_arguments.f2=MVDM_HOST_WOW32_TEST_KEY_A;mvdm_host_wow32_test_relocate_text=TRUE;++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(WU32SetWindowText(&frame)==0 && !mvdm_host_wow32_test_node_count(),"API cleanup survives expired native alias");
 mvdm_host_wow32_test_reset();mvdm_host_wow32_test_arguments.f1=1;mvdm_host_wow32_test_arguments.f2=MVDM_HOST_WOW32_TEST_KEY_A;mvdm_host_wow32_test_mutate_arguments=TRUE;mvdm_host_wow32_test_native_fault=TRUE;trapped=FALSE;
 AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);++mvdm_host_wow32_test_scenarios;
 __try{WU32SetWindowText(&frame);}__except(mvdm_host_wow32_test_caught(GetExceptionCode())){trapped=TRUE;}
 mvdm_host_wow32_test_expect(trapped && mvdm_host_wow32_test_arguments.f2==MVDM_HOST_WOW32_TEST_KEY_B && mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1 && mvdm_host_wow32_test_node_count()==1,"API abort preserves outer reference after argument mutation");
 mvdm_host_wow32_test_reset();mvdm_host_wow32_test_arguments.f1=1;mvdm_host_wow32_test_arguments.f2=0;++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(WU32SetWindowText(&frame)==0 && mvdm_host_wow32_test_native_calls==1 && !mvdm_host_wow32_test_node_count(),"NULL native text preserves void contract");
}
static void mvdm_host_wow32_test_cache_cases(void){
 unsigned a,b,c,d,i;void *blocks[4];PBLKHEADER head;
 mvdm_host_wow32_test_reset();for(a=0;a<4;++a)for(b=0;b<4;++b)for(c=0;c<4;++c)for(d=0;d<4;++d){unsigned order[4];if(a==b || a==c || a==d || b==c || b==d || c==d)continue;order[0]=a;order[1]=b;order[2]=c;order[3]=d;++mvdm_host_wow32_test_scenarios;
  for(i=0;i<4;++i)blocks[i]=original_CacheBlockAllocate(&gParamMap.blkCache,1000);
  for(i=0;i<4;++i)CacheBlockFree(&gParamMap.blkCache,blocks[order[i]]);
  head=gParamMap.blkCache.pCacheFree;mvdm_host_wow32_test_expect(head==(PBLKHEADER)gParamMap.blkCache.pCache && head->dwSize==MAPCACHESIZE && !head->pNext,"original cache all24 release orders coalesce");
 }
 ++mvdm_host_wow32_test_scenarios;blocks[0]=original_CacheBlockAllocate(&gParamMap.blkCache,MAPCACHESIZE*2);mvdm_host_wow32_test_expect(blocks[0] && !IsCacheBlock(&gParamMap.blkCache,blocks[0]),"original native heap fallback");CacheBlockFree(&gParamMap.blkCache,blocks[0]);
}
static void mvdm_host_wow32_test_mutation_cases(void){
 MSGPARAMEX v;unsigned abort;
 mvdm_host_wow32_test_reset();AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);v=mvdm_host_wow32_test_reverse(WM_USER+18,MVDM_HOST_WOW32_TEST_KEY_A);v.lpfnUnThunk16=UnThunkCBMsg16;
 v.uMsg=CB_DIR;v.MsgBuffer->rect.left=WOW_TEXT_MAPPED;++mvdm_host_wow32_test_scenarios;v.lpfnUnThunk16(&v);wow_message_unwind16(&v);
 mvdm_host_wow32_test_expect(mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1 && v.MsgBuffer->rect.left==WOW_TEXT_MAPPED,"native CB_DIR cannot claim unrelated output");
 mvdm_host_wow32_test_reset();mvdm_host_wow32_test_task.dwWOWCompatFlags=WOWCF_NOCBDIRTHUNK;AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_mode_fault=1;
 v=mvdm_host_wow32_test_reverse(OLDCB_DIR,MVDM_HOST_WOW32_TEST_KEY_A);++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(mvdm_host_wow32_test_reverse_start(&v),"combo refresh failure");
 v.lpfnUnThunk16(&v);wow_message_unwind16(&v);mvdm_host_wow32_test_expect(mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1,"combo failed refresh retains outer mapping");
 mvdm_host_wow32_test_reset();AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_mode_fault=1;v=mvdm_host_wow32_test_reverse(WM_SETTEXT,MVDM_HOST_WOW32_TEST_KEY_A);++mvdm_host_wow32_test_scenarios;
 mvdm_host_wow32_test_expect(mvdm_host_wow32_test_reverse_start(&v) && v.lParam==(LONG)mvdm_host_wow32_test_text[0],"failed refresh retains direct text");
 v.lpfnUnThunk16(&v);wow_message_unwind16(&v);
 mvdm_host_wow32_test_expect(mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1,"failed refresh does not release outer mapping");
 mvdm_host_wow32_test_reset();v=mvdm_host_wow32_test_reverse(WM_SETTEXT,MVDM_HOST_WOW32_TEST_KEY_A);++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(mvdm_host_wow32_test_reverse_start(&v),"text mapped before mutation");
 v.lParam=(LONG)mvdm_host_wow32_test_text[19];v.lpfnUnThunk16(&v);wow_message_unwind16(&v);
 mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_node_count(),"release by original guest key");
 mvdm_host_wow32_test_reset();AddParamMap((DWORD)mvdm_host_wow32_test_text[0],MVDM_HOST_WOW32_TEST_KEY_A);mvdm_host_wow32_test_fail_map=TRUE;v=mvdm_host_wow32_test_reverse(WM_SETTEXT,MVDM_HOST_WOW32_TEST_KEY_B);++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(mvdm_host_wow32_test_reverse_start(&v),"text optional constructor before native filter");v.lParam=(LONG)mvdm_host_wow32_test_text[19];v.lpfnUnThunk16(&v);wow_message_unwind16(&v);
 mvdm_host_wow32_test_expect(mvdm_host_wow32_test_references(MVDM_HOST_WOW32_TEST_KEY_A)==1,"REVERSE_TEXT_MUTATION");
 for(abort=0;abort<2;++abort){
  mvdm_host_wow32_test_reset();mvdm_host_wow32_test_task.dwWOWCompatFlags=WOWCF_NOCBDIRTHUNK;v=mvdm_host_wow32_test_reverse(OLDCB_DIR,MVDM_HOST_WOW32_TEST_KEY_A);++mvdm_host_wow32_test_scenarios;mvdm_host_wow32_test_expect(mvdm_host_wow32_test_reverse_start(&v),"CB_DIR constructor before native filter");v.uMsg=CB_GETLBTEXT;v.lParam=(LONG)mvdm_host_wow32_test_text[19];if(!abort)v.lpfnUnThunk16(&v);wow_message_unwind16(&v);
  mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_node_count() && !strcmp(mvdm_host_wow32_test_text[0],"original text"),abort ? "REVERSE_CB_ABORT_MUTATION" : "REVERSE_CB_MUTATION");
 }
 mvdm_host_wow32_test_reset();v=mvdm_host_wow32_test_reverse(WM_USER+18,MVDM_HOST_WOW32_TEST_KEY_A);v.lpfnUnThunk16=UnThunkCBMsg16;v.uMsg=CB_DIR;v.MsgBuffer->rect.left=WOW_TEXT_ACTIVE;++mvdm_host_wow32_test_scenarios;wow_message_unwind16(&v);
 mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_node_count() && v.MsgBuffer->rect.left==WOW_TEXT_ACTIVE,"other combo output is never a text lease");
}
int main(void){unsigned i;for(i=0;i<20;++i)strcpy_s(mvdm_host_wow32_test_text[i],sizeof(mvdm_host_wow32_test_text[i]),"original text");InitParamMap();mvdm_host_wow32_test_map_cases();mvdm_host_wow32_test_reverse_cases();mvdm_host_wow32_test_forward_cases();mvdm_host_wow32_test_api_cases();mvdm_host_wow32_test_cache_cases();mvdm_host_wow32_test_mutation_cases();mvdm_host_wow32_test_reset();free_w(gParamMap.blkCache.pCache);
 printf("PARAMETER_MAP failures=%u scenarios=%u reverse=%u buffer=%u forward=%u\n",mvdm_host_wow32_test_failures,mvdm_host_wow32_test_scenarios,(unsigned)sizeof(MSGPARAMEX),(unsigned)sizeof(MSGTHUNKBUFFER),(unsigned)sizeof(WM32MSGPARAMEX));return mvdm_host_wow32_test_failures ? 1 : 0;
}
