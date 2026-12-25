/* Exact selected original converters, with only lower allocation/memory
 * services doubled. Supplementary fault evidence, never runtime acceptance. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#define FASTCALL __stdcall
typedef WORD HAND16,HWND16,HMENU16,HDC16,HTASK16,HMIDIIN16,HMIDIOUT16,HWAVEIN16,HWAVEOUT16;
typedef DWORD VPVOID,VPINT16,VPSZ,VPPROC,VPRECT16;
typedef VPVOID *PVPVOID;
typedef SHORT INT16;
typedef WORD *PWORD16;
typedef char *PSZ,*LPSZ;
typedef struct {DWORD style;HMODULE hModule;} WW,*PWW;
static struct {DWORD dwWOWCompatFlagsEx;} mvdm_host_wow32_test_thread_data;
#define CURRENTPTD() (&mvdm_host_wow32_test_thread_data)
#include "reverse_types.h"
#include "reverse_xp_contract.h"
typedef EDITWORDBREAKPROCA WBP;
static VPVOID WordBreakProc16;
static WBP W32WordBreakProc;
static BYTE mvdm_host_wow32_test_guest[2048];
static BYTE mvdm_host_wow32_test_heap[2048];
static BOOL mvdm_host_wow32_test_fail_allocate;
static unsigned mvdm_host_wow32_test_allocations,mvdm_host_wow32_test_releases,mvdm_host_wow32_test_bad_copy,mvdm_host_wow32_test_live,mvdm_host_wow32_test_failures,mvdm_host_wow32_test_scenarios,mvdm_host_wow32_test_native_calls;
static void *mvdm_host_wow32_test_memory(DWORD address){return address==0x12340000 ? mvdm_host_wow32_test_guest : NULL;}
static void *mvdm_host_wow32_test_allocate(SIZE_T bytes){++mvdm_host_wow32_test_allocations;if(mvdm_host_wow32_test_fail_allocate || bytes>sizeof(mvdm_host_wow32_test_heap))return NULL;++mvdm_host_wow32_test_live;return mvdm_host_wow32_test_heap;}
static void mvdm_host_wow32_test_release(void *value){if(value){if(value!=mvdm_host_wow32_test_heap || !mvdm_host_wow32_test_live){++mvdm_host_wow32_test_failures;return;}--mvdm_host_wow32_test_live;++mvdm_host_wow32_test_releases;}}
static void mvdm_host_wow32_test_copy(void *target,const void *source,SIZE_T bytes){if(!target || !source){++mvdm_host_wow32_test_bad_copy;return;}memcpy(target,source,bytes);}
static void *malloc_w(SIZE_T bytes){return mvdm_host_wow32_test_allocate(bytes);}
static void free_w(void *value){mvdm_host_wow32_test_release(value);}
static HLOCAL WINAPI mvdm_host_wow32_test_local_allocate(UINT flags,SIZE_T bytes){(void)flags;return (HLOCAL)mvdm_host_wow32_test_allocate(bytes);}
static HLOCAL WINAPI mvdm_host_wow32_test_local_free(HLOCAL value){mvdm_host_wow32_test_release(value);return NULL;}
#undef LocalAlloc
#undef LocalFree
#define LocalAlloc mvdm_host_wow32_test_local_allocate
#define LocalFree mvdm_host_wow32_test_local_free
#undef RtlCopyMemory
#define RtlCopyMemory mvdm_host_wow32_test_copy
#define LOGDEBUG(l,a) ((void)0)
#define LOG_ALWAYS 0
#define WOW32ASSERT(a) ((void)0)
#define INT32(v) ((INT)(SHORT)(v))
#define INT32DEFAULT(v) ((INT)(SHORT)(v))
#define FETCHDWORD(v) ((DWORD)(v))
#define FETCHSHORT(v) ((SHORT)(v))
#define STOREWORD(d,v) ((d)=(WORD)(v))
#define RETURN(v) return v
#define NOTHING
#define GETVDMPTR(v,n,p) ((p)=mvdm_host_wow32_test_memory((DWORD)(v)))
#define FREEVDMPTR(p) ((void)(p))
#define GETPSZPTR(v,p) ((p)=mvdm_host_wow32_test_memory((DWORD)(v)))
#define GETMISCPTR(v,p) GETPSZPTR(v,p)
#define FREEPSZPTR(p) ((void)(p))
#define FLUSHVDMPTR(v,n,p) ((void)(p))
#define PUTINTARRAY16V(v,c,p) putintarray16(v,c,p)
#define GETHMEM16(v) ((WORD)(v))
#define POSTMSG(v) ((v)=0,FALSE)
#define WNDPROC_WOW 0x80000000u
#define WOWCLASS_VIRTUAL_NOT_BIT31 0x4u
#define RET_SUBCLASSPROC 0
#define FUN_WOWWORDBREAKPROC 0
#define VPFN32(v) (v)
#define CallBack16(r,p,f,o) ((void)(r),(void)(p),(void)(f),(void)(o),FALSE)
#define LBCB_CARETOFF (LB_FINDSTRINGEXACT+2)
#ifndef WM_WINHELP
#define WM_WINHELP 0x0038
#endif
static void getrect16(DWORD vp,LPRECT output){(void)vp;(void)output;}
static void putrect16(DWORD vp,LPRECT output){(void)vp;(void)output;}
#include "reverse_exact.h"
static void mvdm_host_wow32_test_check(BOOL value,const char *name){if(!value){++mvdm_host_wow32_test_failures;printf("FAIL %s\n",name);}}
static void mvdm_host_wow32_test_reset(void){mvdm_host_wow32_test_allocations=mvdm_host_wow32_test_releases=mvdm_host_wow32_test_bad_copy=mvdm_host_wow32_test_live=mvdm_host_wow32_test_native_calls=0;memset(mvdm_host_wow32_test_heap,0,sizeof(mvdm_host_wow32_test_heap));}
static BOOL mvdm_host_wow32_test_construct(LPMSGPARAMEX value,UINT message,UINT count,BOOL fail){
 BOOL result;
 ZeroMemory(value,sizeof(*value));value->Parm16.WndProc.wParam=(WORD)count;
 value->Parm16.WndProc.lParam=0x12340000;value->Parm16.WndProc.wMsg=(WORD)message;
 value->lParam=0x12340000;mvdm_host_wow32_test_fail_allocate=fail;
 if(message==EM_REPLACESEL || message==EM_SETTABSTOPS){value->Parm16.WndProc.wMsg=(WORD)(message-EM_GETSEL+WM_USER);result=ThunkEMMsg16(value);}
 else if(message==LB_GETSELITEMS || message==LB_SETTABSTOPS){value->Parm16.WndProc.wMsg=(WORD)(message-LB_ADDSTRING+WM_USER+1);result=ThunkLBMsg16(value);}
 else result=ThunkHelp(value);
 if(result)++mvdm_host_wow32_test_native_calls;
 return result;
}
static void mvdm_host_wow32_test_finish(LPMSGPARAMEX value,UINT message){
 if(message==EM_REPLACESEL || message==EM_SETTABSTOPS)UnThunkEMMsg16(value);
 else if(message==LB_GETSELITEMS || message==LB_SETTABSTOPS)UnThunkLBMsg16(value);
 else UnThunkHelp(value);
}
int main(void){
 static const UINT messages[]={EM_REPLACESEL,EM_SETTABSTOPS,LB_GETSELITEMS,LB_SETTABSTOPS,WM_WINHELP};
 static const char *names[]={"EDIT_REPLACE_ALLOC","EDIT_TABS_ALLOC","LIST_SELECTION_ALLOC","LIST_TABS_ALLOC","HELP_ALLOC"};
 MSGPARAMEX value;unsigned i;BOOL ok;
 for(i=0;i<5;++i){
  mvdm_host_wow32_test_reset();memset(mvdm_host_wow32_test_guest,'x',sizeof(mvdm_host_wow32_test_guest));mvdm_host_wow32_test_guest[512]=0;if(messages[i]==WM_WINHELP)*(WORD *)mvdm_host_wow32_test_guest=512;
  ok=mvdm_host_wow32_test_construct(&value,messages[i],256,TRUE);++mvdm_host_wow32_test_scenarios;
  if(messages[i]==WM_WINHELP){
   mvdm_host_wow32_test_check(ok && mvdm_host_wow32_test_native_calls==1 && value.lParam==0 && !mvdm_host_wow32_test_bad_copy && !mvdm_host_wow32_test_live,"HELP_ALLOC_ORIGINAL_NULL");
   mvdm_host_wow32_test_finish(&value,messages[i]);mvdm_host_wow32_test_check(!mvdm_host_wow32_test_releases && !mvdm_host_wow32_test_live,"HELP_ALLOC_NULL_RELEASE");
  }else mvdm_host_wow32_test_check(!ok && !mvdm_host_wow32_test_native_calls && !mvdm_host_wow32_test_bad_copy && !mvdm_host_wow32_test_live,names[i]);
  mvdm_host_wow32_test_reset();memset(mvdm_host_wow32_test_guest,'x',sizeof(mvdm_host_wow32_test_guest));mvdm_host_wow32_test_guest[512]=0;if(messages[i]==WM_WINHELP)*(WORD *)mvdm_host_wow32_test_guest=512;
  mvdm_host_wow32_test_check(mvdm_host_wow32_test_construct(&value,messages[i],256,FALSE),"normal constructor");++mvdm_host_wow32_test_scenarios;
  mvdm_host_wow32_test_check(mvdm_host_wow32_test_allocations==1 && mvdm_host_wow32_test_live==1,"heap acquired once");
  if(messages[i]==LB_GETSELITEMS){((INT *)value.lParam)[0]=3;((INT *)value.lParam)[1]=7;value.lReturn=2;}
  else if(messages[i]==WM_WINHELP)mvdm_host_wow32_test_check(!memcmp((void *)value.lParam,mvdm_host_wow32_test_guest,512),"help copied exact");
  else if(messages[i]==EM_REPLACESEL)mvdm_host_wow32_test_check(!memcmp((void *)value.lParam,mvdm_host_wow32_test_guest,513),"replacement copied exact");
  else mvdm_host_wow32_test_check(((INT *)value.lParam)[0]==(SHORT)0x7878,"tabs widened");
  mvdm_host_wow32_test_finish(&value,messages[i]);mvdm_host_wow32_test_check(!mvdm_host_wow32_test_live && mvdm_host_wow32_test_releases==1 && !mvdm_host_wow32_test_bad_copy,"normal release once");
  if(messages[i]==LB_GETSELITEMS)mvdm_host_wow32_test_check(((SHORT *)mvdm_host_wow32_test_guest)[0]==3 && ((SHORT *)mvdm_host_wow32_test_guest)[1]==7,"selection narrowed");
  if(i>0 && i<4){
   mvdm_host_wow32_test_reset();mvdm_host_wow32_test_check(mvdm_host_wow32_test_construct(&value,messages[i],1,TRUE),"inline ignores failing heap");++mvdm_host_wow32_test_scenarios;
   mvdm_host_wow32_test_check(!mvdm_host_wow32_test_allocations && value.lParam==(LONG)value.MsgBuffer,"original inline capacity");value.lReturn=0;mvdm_host_wow32_test_finish(&value,messages[i]);mvdm_host_wow32_test_check(!mvdm_host_wow32_test_releases,"inline not freed");
   mvdm_host_wow32_test_reset();mvdm_host_wow32_test_check(mvdm_host_wow32_test_construct(&value,messages[i],0,TRUE),"zero count unchanged");++mvdm_host_wow32_test_scenarios;
   mvdm_host_wow32_test_check(!mvdm_host_wow32_test_allocations,"zero count no heap");value.lReturn=0;mvdm_host_wow32_test_finish(&value,messages[i]);
   if(messages[i]==EM_SETTABSTOPS || messages[i]==LB_SETTABSTOPS){
    unsigned before=mvdm_host_wow32_test_failures;
    mvdm_host_wow32_test_reset();mvdm_host_wow32_test_check(mvdm_host_wow32_test_construct(&value,messages[i],0xffff,TRUE),"negative count submitted unchanged");++mvdm_host_wow32_test_scenarios;
    mvdm_host_wow32_test_check(!mvdm_host_wow32_test_allocations && value.lParam==0x12340000,"negative count acquires no array");
    value.lReturn=0;mvdm_host_wow32_test_finish(&value,messages[i]);
    mvdm_host_wow32_test_check(mvdm_host_wow32_test_failures==before && !mvdm_host_wow32_test_releases,messages[i]==EM_SETTABSTOPS ? "EDIT_TABS_SIGNED_RELEASE" : "LIST_TABS_SIGNED_RELEASE");
   }
  }
 }
 {
  INT stops[2]={4,8};
  HWND list=CreateWindowA("LISTBOX","",WS_POPUP|LBS_USETABSTOPS,0,0,80,40,NULL,NULL,NULL,NULL);
  ++mvdm_host_wow32_test_scenarios;
  mvdm_host_wow32_test_check(list && SendMessageA(list,LB_SETTABSTOPS,2,(LPARAM)stops),"native list tab stops");
  ++mvdm_host_wow32_test_scenarios;
  mvdm_host_wow32_test_check(SendMessageA(list,LB_SETTABSTOPS,0,0) &&
        SendMessageA(list,LB_SETTABSTOPS,0,0),"native tab repeated reset");
  ++mvdm_host_wow32_test_scenarios;
  mvdm_host_wow32_test_check(SendMessageA(list,LB_SETTABSTOPS,2,(LPARAM)stops) &&
        DestroyWindow(list) && !IsWindow(list),"native tab reacquire and destroy");
 }
 printf("REVERSE_CONSTRUCTION failures=%u scenarios=%u buffer=%u record=%u\n",mvdm_host_wow32_test_failures,mvdm_host_wow32_test_scenarios,(unsigned)sizeof(value.MsgBuffer),(unsigned)sizeof(value));
 return mvdm_host_wow32_test_failures ? 1 : 0;
}
