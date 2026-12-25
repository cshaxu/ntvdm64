/* Direct message construction and lifetime checks with controlled providers
 * for allocation, guest mappings and window services. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#define FASTCALL __stdcall
typedef WORD HAND16,HMEM16,HMENU16,HWND16,HDC16,HTASK16,HMIDIIN16,HMIDIOUT16,HWAVEIN16,HWAVEOUT16,BOOL16;
typedef DWORD VPWNDPROC,VPVOID,VPBYTE,VPSZ,VPPROC,VPINT16,VPRECT16;
#define GlobalLock16 WOWGlobalLockSize16
#define GlobalUnlockFree16 WOWGlobalUnlockFree16
typedef LPSTR LPSZ;
typedef struct {DWORD ExStyle,style,vpfnDlgProc;int iClass;} WW,*PWW;
#include "message_construction_types.h"
typedef MSG16 *PMSG16;
typedef struct {DWORD unused;} BLKCACHE,*PBLKCACHE;
#define MAXNODEALIAS 0x10
#define ARRAYCOUNT(a) (sizeof(a)/sizeof((a)[0]))
#define PARAM_16 1
#define PARAM_32 2
#include "message_construction_map_types.h"
#include "message_construction_messages.h"
BOOL DeleteParamMap(DWORD,UINT,BOOL *);
typedef struct mvdm_host_wow32_test_task_tag {DWORD dwWOWCompatFlags;HAND16 htask16;DWORD vpStack,vpCBStack,dwFlags;int cStackAlloc16;} mvdm_host_wow32_test_ptd_value,*PTD;
#include "message_construction_lifetime.h"
typedef struct {WORD cbData;BYTE data[14];} HLP,*LPHLP;
#define WOWCF_DSBASEDSTRINGPOINTERS 1
#define CURRENTPTD() mvdm_host_wow32_test_current_task
/* XP tracks callback-stack allocation depth in cStackAlloc16. */
#define TDF_IGNOREINPUT 2u
#define THUNKMSG TRUE
#define UNTHUNKMSG FALSE
#define OLDCB_DIR (WM_USER+5)
#define SIZE_BOGUS 256
#ifndef WM_WINHELP
#define WM_WINHELP 0x0038
#endif
static mvdm_host_wow32_test_ptd_value mvdm_host_wow32_test_task={0,0x1234,0,0,0};
static PTD mvdm_host_wow32_test_current_task=&mvdm_host_wow32_test_task;
static BOOL mvdm_host_wow32_test_worker_live=TRUE;
static BYTE mvdm_host_wow32_test_callback_stack[4096];
static MSG16 mvdm_host_wow32_test_dialog_input;
#define MVDM_HOST_WOW32_TEST_STACK_BASE 0x3000f000u
static WW mvdm_host_wow32_test_words;
static BOOL mvdm_host_wow32_test_dead_window;
typedef struct {BYTE bytes[256];unsigned kind,locks;} mvdm_host_wow32_test_slot;
static mvdm_host_wow32_test_slot mvdm_host_wow32_test_slots[64];
static unsigned mvdm_host_wow32_test_fail_at,mvdm_host_wow32_test_allocations,mvdm_host_wow32_test_bad_map,mvdm_host_wow32_test_bad_fill,mvdm_host_wow32_test_bad_foreign,mvdm_host_wow32_test_failures,mvdm_host_wow32_test_scenarios;
static unsigned mvdm_host_wow32_test_map_fail,mvdm_host_wow32_test_map_live,mvdm_host_wow32_test_map_allocations,mvdm_host_wow32_test_flat_release,mvdm_host_wow32_test_relocated;
static unsigned mvdm_host_wow32_test_fault_at,mvdm_host_wow32_test_fault_step,mvdm_host_wow32_test_release_fault_at,mvdm_host_wow32_test_release_calls;
static unsigned mvdm_host_wow32_test_native_locks,mvdm_host_wow32_test_global_locks,mvdm_host_wow32_test_global_unlocks,mvdm_host_wow32_test_foreground_calls;
static BOOL mvdm_host_wow32_test_post_callback_fault,mvdm_host_wow32_test_copyout_fault,mvdm_host_wow32_test_callback_fault,mvdm_host_wow32_test_callback_reject;
static const DWORD mvdm_host_wow32_test_fault_code=0xe0447101u;
static BYTE mvdm_host_wow32_test_poison[256];
static char mvdm_host_wow32_test_text[32]="original text",mvdm_host_wow32_test_moved_text[32]="original text";
#define MVDM_HOST_WOW32_TEST_TEXT_FAR 0x10001000u
static VPVOID mvdm_host_wow32_test_far_value(unsigned i){return 0x20000000u+i*0x1000u;}
static void *mvdm_host_wow32_test_guest_pointer(DWORD value){
 unsigned i;
 if(mvdm_host_wow32_test_fault_at && ++mvdm_host_wow32_test_fault_step==mvdm_host_wow32_test_fault_at)RaiseException(mvdm_host_wow32_test_fault_code,0,0,NULL);
 if(value>=MVDM_HOST_WOW32_TEST_STACK_BASE && value<MVDM_HOST_WOW32_TEST_STACK_BASE+sizeof(mvdm_host_wow32_test_callback_stack))return mvdm_host_wow32_test_callback_stack+value-MVDM_HOST_WOW32_TEST_STACK_BASE;
 if(value==0x10002000u)return &mvdm_host_wow32_test_dialog_input;
 if(value==MVDM_HOST_WOW32_TEST_TEXT_FAR)return mvdm_host_wow32_test_relocated ? mvdm_host_wow32_test_moved_text : mvdm_host_wow32_test_text;
 for(i=0;i<64;++i)if(mvdm_host_wow32_test_slots[i].kind && value==mvdm_host_wow32_test_far_value(i))return mvdm_host_wow32_test_slots[i].bytes;
 ++mvdm_host_wow32_test_bad_map;return mvdm_host_wow32_test_poison;
}
static unsigned mvdm_host_wow32_test_owned(void){unsigned i,n=0;for(i=0;i<64;++i)if(mvdm_host_wow32_test_slots[i].kind==1)++n;return n;}
static VPVOID mvdm_host_wow32_test_allocate_guest(unsigned bytes,unsigned kind){
 unsigned i;
 if(kind==1 && ++mvdm_host_wow32_test_allocations==mvdm_host_wow32_test_fail_at)return 0;
 if(bytes>256){++mvdm_host_wow32_test_bad_map;return 0;}
 for(i=0;i<64;++i)if(!mvdm_host_wow32_test_slots[i].kind){mvdm_host_wow32_test_slots[i].kind=kind;memset(mvdm_host_wow32_test_slots[i].bytes,0,sizeof(mvdm_host_wow32_test_slots[i].bytes));return mvdm_host_wow32_test_far_value(i);}
 return 0;
}
static VPVOID FASTCALL malloc16(UINT bytes){return mvdm_host_wow32_test_allocate_guest(bytes,1);}
static BOOL FASTCALL free16(VPVOID value){
 unsigned i;
 for(i=0;i<64;++i)if(mvdm_host_wow32_test_slots[i].kind && mvdm_host_wow32_test_far_value(i)==value){
  if(mvdm_host_wow32_test_slots[i].kind!=1){++mvdm_host_wow32_test_bad_foreign;return FALSE;}
  mvdm_host_wow32_test_slots[i].kind=0;
  if(++mvdm_host_wow32_test_release_calls==mvdm_host_wow32_test_release_fault_at)RaiseException(mvdm_host_wow32_test_fault_code,0,0,NULL);
  return TRUE;
 }
 ++mvdm_host_wow32_test_bad_foreign;return FALSE;
}
static void mvdm_host_wow32_test_fill_memory(void *pointer,SIZE_T bytes,BYTE value){
 if(pointer==mvdm_host_wow32_test_poison)++mvdm_host_wow32_test_bad_fill;
 if(bytes<=256)memset(pointer,value,bytes);else ++mvdm_host_wow32_test_bad_fill;
}
static void putstr16(VPVOID value,const char *source,INT bytes){memcpy(mvdm_host_wow32_test_guest_pointer(value),source,(size_t)bytes);}
static void getstr16(VPVOID value,char *target,INT bytes){
 const char *source=mvdm_host_wow32_test_guest_pointer(value);
 if(mvdm_host_wow32_test_copyout_fault){if(bytes)target[0]=source[0];RaiseException(mvdm_host_wow32_test_fault_code,0,0,NULL);}
 memcpy(target,source,bytes<0 ? strlen(source)+1 : (size_t)bytes);
}
static LONG mvdm_host_wow32_test_fixture_window_words(void){return mvdm_host_wow32_test_dead_window ? 0 : (LONG)&mvdm_host_wow32_test_words;}
static BOOL mvdm_host_wow32_test_fixture_foreground(HWND value){(void)value;++mvdm_host_wow32_test_foreground_calls;return TRUE;}
BOOL WINAPI wow_user_worker_active(void){return mvdm_host_wow32_test_worker_live;}
static BOOL W32CheckThunkParamFlag(void){return TRUE;}
static void *GetPModeVDMPointer(DWORD value,DWORD ignored){(void)ignored;return mvdm_host_wow32_test_guest_pointer(value);}
static void *CacheBlockAllocate(PBLKCACHE cache,DWORD bytes){
 void *value;(void)cache;++mvdm_host_wow32_test_map_allocations;if(mvdm_host_wow32_test_map_fail)return NULL;
 value=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,bytes);if(value)++mvdm_host_wow32_test_map_live;return value;
}
static void CacheBlockFree(PBLKCACHE cache,void *value){(void)cache;if(value){HeapFree(GetProcessHeap(),0,value);--mvdm_host_wow32_test_map_live;}}
static VPVOID GlobalAllocLock16(UINT flags,DWORD bytes,HAND16 *handle){
 VPVOID value=malloc16(bytes);(void)flags;
 if(value){unsigned index=(value-0x20000000u)/0x1000u;mvdm_host_wow32_test_slots[index].locks=1;
  if(handle)*handle=(HAND16)(index+1);}
 return value; /* Failure deliberately leaves caller's output untouched. */
}
static VPVOID WINAPI GlobalLock16(HMEM16 handle,LPDWORD bytes){
 if(!handle || handle>64 || !mvdm_host_wow32_test_slots[handle-1].kind)return 0;
 ++mvdm_host_wow32_test_slots[handle-1].locks;++mvdm_host_wow32_test_global_locks;if(bytes)*bytes=256;return mvdm_host_wow32_test_far_value(handle-1);
}
static BOOL GlobalUnlock16(HAND16 handle){
 if(!handle || handle>64 || !mvdm_host_wow32_test_slots[handle-1].locks){++mvdm_host_wow32_test_bad_foreign;return FALSE;}
 --mvdm_host_wow32_test_slots[handle-1].locks;++mvdm_host_wow32_test_global_unlocks;return mvdm_host_wow32_test_slots[handle-1].locks!=0;
}
static HMEM16 WINAPI GlobalUnlockFree16(VPVOID value){
 unsigned index=(value-0x20000000u)/0x1000u;
 if(index>=64 || !mvdm_host_wow32_test_slots[index].kind){++mvdm_host_wow32_test_bad_foreign;return 0;}
 if(mvdm_host_wow32_test_slots[index].locks)--mvdm_host_wow32_test_slots[index].locks;
 if(!mvdm_host_wow32_test_slots[index].locks)(void)free16(value);
 return 0;
}
static void *mvdm_host_wow32_test_fixture_native_lock(HGLOBAL handle){++mvdm_host_wow32_test_native_locks;return (void *)handle;}
static BOOL mvdm_host_wow32_test_fixture_native_unlock(HGLOBAL handle){(void)handle;--mvdm_host_wow32_test_native_locks;return FALSE;}
#undef GlobalLock
#undef GlobalUnlock
#define GlobalLock mvdm_host_wow32_test_fixture_native_lock
#define GlobalUnlock mvdm_host_wow32_test_fixture_native_unlock
#define LOG_ALWAYS 0
#define LOGDEBUG(level,args) ((void)0)
#ifdef TRANSACTION_GROUP
#define WOWCLASS_EDIT 4 /* Original walias.h, not a native private class. */
static BOOL mvdm_host_wow32_test_notification_fault;
VPVOID FASTCALL stackalloc16(UINT);
VOID FASTCALL StackFree16(UINT);
static LRESULT CALLBACK mvdm_host_wow32_test_notification_proc(HWND w,UINT m,WPARAM p,LPARAM l){
 (void)w;(void)m;(void)p;(void)l;
 (void)stackalloc16(4);
 if(mvdm_host_wow32_test_notification_fault)RaiseException(mvdm_host_wow32_test_fault_code,0,0,NULL);
 StackFree16(4);
 return 42;
}
#define GetStdClassWndProc(c) ((WNDPROC)mvdm_host_wow32_test_notification_proc)
#undef CallWindowProc
#define CallWindowProc(fn,w,m,p,l) (fn)(w,m,p,l)
#endif
#define WOW32ASSERT(x) ((void)0)
#define WOW32ASSERTMSG(x,s) ((void)0)
#undef GetWindowLong
#define GetWindowLong(w,i) mvdm_host_wow32_test_fixture_window_words()
#define GETICLASS(window,handle) ((window)->iClass)
#define UnMarkWOWProc(value,result) ((result)=((value)&0x3fffffffu)|(((value)&0x00060000u)<<13)|0x00060000u)
#define GWL_WOWWORDS (-100)
#define GETHWND16(v) ((WORD)(ULONG_PTR)(v))
#define GETHINST16(v) ((WORD)(ULONG_PTR)(v))
#define GETHMENU16(v) ((WORD)(ULONG_PTR)(v))
#define GETHWNDIA16(v) ((WORD)(ULONG_PTR)(v))
#define HWNDIA32(v) ((HWND)(LONG_PTR)(SHORT)(v))
#define HCURSOR32(v) ((HCURSOR)(ULONG_PTR)(WORD)(v))
#define HWND32(v) ((HWND)(LONG_PTR)(SHORT)(v))
#define HIW(v) (*(WORD *)((BYTE *)&(v)+2))
#define HIW16(v) HIWORD(v)
#define LOW(v) (*(WORD *)&(v))
#define GETVDMPTR(v,n,p) ((p)=mvdm_host_wow32_test_guest_pointer((DWORD)(v)))
#define FREEVDMPTR(p) ((void)(p))
#define FLUSHVDMPTR(v,n,p) ((void)(p))
#define GETMISCPTR(v,p) ((p)=mvdm_host_wow32_test_guest_pointer((DWORD)(v)))
#define FREEMISCPTR(p) ((void)(p))
#define GETPSZPTR(v,p) ((p)=(v) ? mvdm_host_wow32_test_guest_pointer((DWORD)(v)) : NULL)
#define FREEPSZPTR(p) ((void)(p),++mvdm_host_wow32_test_flat_release)
#define STOREDWORD(d,v) (*(DWORD *)&(d)=(DWORD)(v))
#define STORELONG(d,v) (*(LONG *)&(d)=(LONG)(v))
#define STOREWORD(d,v) (*(WORD *)&(d)=(WORD)(v))
#define FETCHWORD(v) ((WORD)(v))
#define FETCHDWORD(v) ((DWORD)(v))
#define FETCHLONG(v) ((LONG)(v))
VOID FASTCALL StackFree16(UINT);
#define stackfree16(v,cb) StackFree16(cb)
#undef RtlFillMemory
#define RtlFillMemory mvdm_host_wow32_test_fill_memory
#undef RegisterWindowMessage
#define RegisterWindowMessage(s) ((UINT)0xc001)
#undef SetForegroundWindow
#define SetForegroundWindow mvdm_host_wow32_test_fixture_foreground
PVOID ParamMapUpdateNode(DWORD,UINT,VOID *);
BOOL FASTCALL WM32MDICreate(LPWM32MSGPARAMEX);
static void putmsg16(VPVOID value,const MSG *message){memcpy(mvdm_host_wow32_test_guest_pointer(value),message,18);}
static void putrect16(VPVOID value,const RECT *rectangle){
 PRECT16 target=mvdm_host_wow32_test_guest_pointer(value);target->left=(SHORT)rectangle->left;target->top=(SHORT)rectangle->top;
 target->right=(SHORT)rectangle->right;target->bottom=(SHORT)rectangle->bottom;
}
#define PUTRECT16 putrect16
static void putpaintstruct16(VPVOID value,const PAINTSTRUCT *paint){memcpy(mvdm_host_wow32_test_guest_pointer(value),paint,sizeof(*paint));}
static BOOL FASTCALL WM32CopyData(LPWM32MSGPARAMEX value){(void)value;++mvdm_host_wow32_test_failures;return FALSE;}
VOID FASTCALL UnThunkCBMsg16(LPMSGPARAMEX);
#ifdef TRANSACTION_GROUP
typedef struct {DWORD Proc16;INT iHook;HHOOK hHook;} HOOKSTATEDATA,*LPHOOKSTATEDATA;
typedef DWORD *PVPVOID;
#define RET_HOOKPROC 1
#define RET_WNDPROC 3
static BOOL gfIgnoreInputAssertGiven;
static struct { BOOL (FASTCALL *lpfnM32)(LPWM32MSGPARAMEX); } aw32Msg[WM_USER];
static BOOL FASTCALL WM32NoThunking(LPWM32MSGPARAMEX p){(void)p;return TRUE;}
static void BlockWOWIdle(BOOL block){(void)block;}
#define WOWCLASS_UNKNOWN 0
static PWW FindPWW(HWND window){(void)window;return mvdm_host_wow32_test_dead_window ? NULL : &mvdm_host_wow32_test_words;}
static LRESULT mvdm_host_wow32_test_fixture_send_message(HWND window,UINT message,WPARAM wp,LPARAM lp){(void)window;(void)message;(void)wp;(void)lp;return 3;}
#undef SendMessage
#define SendMessage mvdm_host_wow32_test_fixture_send_message
static void mvdm_host_wow32_test_getrect16(VPVOID value,RECT *rectangle){
 PRECT16 source=mvdm_host_wow32_test_guest_pointer(value);rectangle->left=source->left;rectangle->top=source->top;
 rectangle->right=source->right;rectangle->bottom=source->bottom;
}
#define GETRECT16 mvdm_host_wow32_test_getrect16
#define ALLOCVDMPTR GETVDMPTR
static void putintarray16(VPVOID value,INT count,const INT *array){
 SHORT *target=mvdm_host_wow32_test_guest_pointer(value);INT i;for(i=0;i<count;++i)target[i]=(SHORT)array[i];
}
static void getintarray16(VPVOID value,INT count,INT *array){
 SHORT *source=mvdm_host_wow32_test_guest_pointer(value);INT i;for(i=0;i<count;++i)array[i]=source[i];
}
#define PUTCBTACTIVATESTRUCT16(p,v) ((p)->fMouse=(WORD)(v)->fMouse,(p)->hWndActive=GETHWND16((v)->hWndActive))
#define GETCBTACTIVATESTRUCT16(p,v) ((v)->fMouse=(p)->fMouse,(v)->hWndActive=HWND32((p)->hWndActive))
#define PUTEVENTMSG16(p,v) ((p)->message=(WORD)(v)->message,(p)->paramL=(WORD)(v)->paramL,(p)->paramH=(WORD)(v)->paramH,(p)->time=(v)->time)
#define PUTMOUSEHOOKSTRUCT16(p,v) ((p)->pt.x=(SHORT)(v)->pt.x,(p)->pt.y=(SHORT)(v)->pt.y,(p)->hwnd=GETHWND16((v)->hwnd))
#define GETMOUSEHOOKSTRUCT16(p,v) ((v)->pt.x=(p)->pt.x,(v)->pt.y=(p)->pt.y,(v)->hwnd=HWND32((p)->hwnd))
static unsigned mvdm_host_wow32_test_callback_count;
static BOOL CallBack16(INT id,PARM16 *parameters,VPPROC procedure,PVPVOID result){
 (void)parameters;(void)procedure;++mvdm_host_wow32_test_callback_count;
 if(id!=RET_HOOKPROC && id!=RET_WNDPROC)++mvdm_host_wow32_test_failures;
 if(mvdm_host_wow32_test_callback_fault)RaiseException(mvdm_host_wow32_test_fault_code,0,0,NULL);
 if(mvdm_host_wow32_test_post_callback_fault)mvdm_host_wow32_test_fault_at=1;
 *result=0;return !mvdm_host_wow32_test_callback_reject;
}
#endif
#ifdef TRANSACTION_GROUP
static unsigned mvdm_host_wow32_test_dialog_native_calls;
static BOOL mvdm_host_wow32_test_dialog_native_fault,mvdm_host_wow32_test_dialog_convert_reject;
BOOL FASTCALL ThunkWMMsg16(LPMSGPARAMEX);
VOID FASTCALL UnThunkWMMsg16(LPMSGPARAMEX);
static BOOL FASTCALL mvdm_host_wow32_test_fixture_dialog_convert(LPMSGPARAMEX p){
 if(mvdm_host_wow32_test_dialog_convert_reject){p->MsgBuffer->ownershipFlags=0;return FALSE;}
 return ThunkWMMsg16(p);
}
static BOOL (FASTCALL *apfnThunkMsg16[])(LPMSGPARAMEX)={mvdm_host_wow32_test_fixture_dialog_convert,mvdm_host_wow32_test_fixture_dialog_convert};
static VOID (FASTCALL *apfnUnThunkMsg16[])(LPMSGPARAMEX)={UnThunkWMMsg16,UnThunkWMMsg16};
#define WOWCLASS_NOTHUNK 255
#define WOWCLASS_WIN16 1
#define NUMEL ARRAYCOUNT
#define INT32(v) ((INT)(SHORT)(v))
typedef struct {WORD f1;DWORD f2;} ISDIALOGMESSAGE16,*PISDIALOGMESSAGE16;
typedef void *PVDMFRAME;
#define GETARGPTR(f,n,p) ((p)=(PISDIALOGMESSAGE16)(f))
#define FREEARGPTR(p) ((void)(p))
#define GETFRAMEPTR(v,p) ((void)(v),(void)(p))
#define GETBOOL16(v) ((ULONG)(BOOL)(v))
#define FETCHSHORT(v) ((SHORT)(v))
#define MSG16NEEDSTHUNKING(p) ((p)->iClass!=WOWCLASS_NOTHUNK)
#define RETURN(v) return (v)
static void mvdm_host_wow32_test_expect(BOOL condition,const char *name);
static LONG WINAPI mvdm_host_wow32_test_fixture_next(HHOOK hook,int code,WPARAM wp,LPARAM lp){
 (void)hook;(void)wp;
 if(code==HCBT_CREATEWND){
  LPCBT_CREATEWND cbt=(LPCBT_CREATEWND)lp;
  mvdm_host_wow32_test_expect((DWORD)cbt->lpcs==7 && cbt->hwndInsertAfter==(HWND)11,"CBT_REVERSE_INPUT");
  if(mvdm_host_wow32_test_callback_fault)RaiseException(mvdm_host_wow32_test_fault_code,0,0,NULL);
  cbt->hwndInsertAfter=(HWND)15;
 }
 return 0x12340005;
}
#define CallNextHookEx mvdm_host_wow32_test_fixture_next
static BOOL mvdm_host_wow32_test_fixture_isdialog(HWND w,MSG *m){
 (void)w;(void)m;++mvdm_host_wow32_test_dialog_native_calls;
 if(mvdm_host_wow32_test_dialog_native_fault)RaiseException(mvdm_host_wow32_test_fault_code,0,0,NULL);
 return TRUE;
}
#undef IsDialogMessage
#define IsDialogMessage mvdm_host_wow32_test_fixture_isdialog
#endif
#define GetNMHDRextensionSize(p) (++mvdm_host_wow32_test_failures,sizeof(*(p)))
#ifndef NM_LAST

typedef struct {DWORD Flags,vpData;} mvdm_host_wow32_test_common_dialog_input,*PCOMMDLGTD;
enum { msgFILEOK=0xc000,msgSHAREVIOLATION,msgCOLOROK,msgWOWDIRCHANGE,msgWOWLFCHANGE,msgWOWCHOOSEFONT,
WM_CHOOSEFONT_GETLOGFONT,WOWCD_ISCHOOSEFONT=1 };
#define WM32msgFILEOK WM32NoThunking
#define WM32msgCOLOROK WM32NoThunking
#define WM32msgWOWDIRCHANGE WM32NoThunking
#define WM32msgWOWLFCHANGE WM32NoThunking
#define WM32msgCHOOSEFONTGETLOGFONT WM32NoThunking
#define NM_LAST ((UINT)-99)
#endif
#include "message_construction_exact_body.h"

static void mvdm_host_wow32_test_expect(BOOL condition,const char *name){if(!condition){printf("FAIL %s\n",name);++mvdm_host_wow32_test_failures;}}
static void mvdm_host_wow32_test_reset_case(void){
 /* Explicit fixture reset is not evidence of the owner's successful free. */
 FreeParamMap(mvdm_host_wow32_test_task.htask16);memset(mvdm_host_wow32_test_slots,0,sizeof(mvdm_host_wow32_test_slots));memset(&mvdm_host_wow32_test_words,0,sizeof(mvdm_host_wow32_test_words));
 mvdm_host_wow32_test_allocations=mvdm_host_wow32_test_fail_at=mvdm_host_wow32_test_bad_map=mvdm_host_wow32_test_bad_fill=mvdm_host_wow32_test_bad_foreign=0;mvdm_host_wow32_test_map_fail=mvdm_host_wow32_test_map_allocations=mvdm_host_wow32_test_flat_release=mvdm_host_wow32_test_relocated=0;
 mvdm_host_wow32_test_task.dwWOWCompatFlags=0;mvdm_host_wow32_test_dead_window=FALSE;++mvdm_host_wow32_test_scenarios;
 mvdm_host_wow32_test_task.vpStack=MVDM_HOST_WOW32_TEST_STACK_BASE+0xf00;mvdm_host_wow32_test_task.vpCBStack=MVDM_HOST_WOW32_TEST_STACK_BASE+0xd00;mvdm_host_wow32_test_task.dwFlags=0;mvdm_host_wow32_test_task.cStackAlloc16=0;
 mvdm_host_wow32_test_current_task=&mvdm_host_wow32_test_task;mvdm_host_wow32_test_worker_live=TRUE;mvdm_host_wow32_test_fault_at=mvdm_host_wow32_test_fault_step=mvdm_host_wow32_test_release_fault_at=mvdm_host_wow32_test_release_calls=0;
 mvdm_host_wow32_test_native_locks=mvdm_host_wow32_test_global_locks=mvdm_host_wow32_test_global_unlocks=mvdm_host_wow32_test_foreground_calls=0;mvdm_host_wow32_test_copyout_fault=mvdm_host_wow32_test_callback_fault=mvdm_host_wow32_test_callback_reject=FALSE;
}
static WM32MSGPARAMEX mvdm_host_wow32_test_make_message(void *payload,UINT message,UINT count){
 WM32MSGPARAMEX value;memset(&value,0,sizeof(value));value.fThunk=TRUE;
 value.lParam=(LONG)payload;value.uMsg=message;value.uParam=count;
 value.Parm16.WndProc.lParam=(LONG)payload;value.Parm16.WndProc.wParam=(WORD)count;
 value.pww=&mvdm_host_wow32_test_words;return value;
}
static void mvdm_host_wow32_test_get_text_cases(void){
 unsigned compat,answer;char output[16];WM32MSGPARAMEX value;BOOL ok;
 mvdm_host_wow32_test_reset_case();mvdm_host_wow32_test_fail_at=1;value=mvdm_host_wow32_test_make_message(output,WM_GETTEXT,8);
 ok=WM32GetText(&value);
 mvdm_host_wow32_test_expect(!ok && !mvdm_host_wow32_test_bad_map && !mvdm_host_wow32_test_bad_fill && !mvdm_host_wow32_test_owned(),"GETTEXT_CONSTRUCTOR");
 for(compat=0;compat<2;++compat)for(answer=0;answer<4;++answer){
  mvdm_host_wow32_test_reset_case();mvdm_host_wow32_test_task.dwWOWCompatFlags=compat ? WOWCF_DSBASEDSTRINGPOINTERS : 0;
  memset(output,0,sizeof(output));value=mvdm_host_wow32_test_make_message(output,WM_GETTEXT,8);
  mvdm_host_wow32_test_expect(WM32GetText(&value),"GETTEXT_NORMAL_CONSTRUCT");
  memcpy(mvdm_host_wow32_test_guest_pointer(value.Parm16.WndProc.lParam),"abc",4);
  value.fThunk=FALSE;value.lReturn=answer;
  mvdm_host_wow32_test_expect(WM32GetText(&value) && value.lReturn==(answer==2 ? 2 : 3) && !strcmp(output,"abc") &&
   !mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_map && !mvdm_host_wow32_test_bad_fill,"GETTEXT_ORIGINAL_QUIRKS");
 }
 mvdm_host_wow32_test_reset_case();memset(output,0x55,sizeof(output));value=mvdm_host_wow32_test_make_message(output,WM_GETTEXT,0);
 mvdm_host_wow32_test_expect(WM32GetText(&value),"GETTEXT_ZERO_CONSTRUCT");value.fThunk=FALSE;value.lReturn=0;
 mvdm_host_wow32_test_expect(WM32GetText(&value) && output[0]==0x55 && !mvdm_host_wow32_test_owned(),"GETTEXT_ZERO_UNTOUCHED");
 mvdm_host_wow32_test_reset_case();memset(output,0,sizeof(output));value=mvdm_host_wow32_test_make_message(output,WM_GETTEXT,0);
 mvdm_host_wow32_test_expect(WM32GetText(&value),"GETTEXT_ZERO_LEGACY_CONSTRUCT");
 memcpy(mvdm_host_wow32_test_guest_pointer(value.Parm16.WndProc.lParam),"abc",4);value.fThunk=FALSE;value.lReturn=3;
 mvdm_host_wow32_test_expect(WM32GetText(&value) && !strcmp(output,"abc") && !mvdm_host_wow32_test_owned(),"GETTEXT_ZERO_LEGACY_COPY");
}
static MDICREATESTRUCT mvdm_host_wow32_test_mdi_input(void){
 MDICREATESTRUCT value;memset(&value,0,sizeof(value));value.szClass="inner";value.szTitle="inner title";return value;
}
static void mvdm_host_wow32_test_mdi_cases(void){
 unsigned stage,mode;MDICREATESTRUCT mdi;CREATESTRUCT create;
 WM32MSGPARAMEX value;VPVOID foreign;BOOL ok;
 for(stage=1;stage<=3;++stage){
  mvdm_host_wow32_test_reset_case();mdi=mvdm_host_wow32_test_mdi_input();mvdm_host_wow32_test_fail_at=stage;value=mvdm_host_wow32_test_make_message(&mdi,WM_MDICREATE,0);
  mvdm_host_wow32_test_expect(!WM32MDICreate(&value) && !mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign,"MDI_PARTIAL_ROLLBACK");
 }
 mvdm_host_wow32_test_reset_case();mdi=mvdm_host_wow32_test_mdi_input();value=mvdm_host_wow32_test_make_message(&mdi,WM_MDICREATE,0);
 mvdm_host_wow32_test_expect(WM32MDICreate(&value) && mvdm_host_wow32_test_owned()==3,"MDI_NORMAL_CONSTRUCT");
 foreign=mvdm_host_wow32_test_allocate_guest(32,3);
 ((PMDICREATESTRUCT16)mvdm_host_wow32_test_guest_pointer(value.Parm16.WndProc.lParam))->vpszTitle=foreign;
 value.fThunk=FALSE;value.lpfnM32=WM32MDICreate;
 ok=WM32MDICreate(&value);wow_message_unwind32(&value);
 mvdm_host_wow32_test_expect(ok && !mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign,"MDI_TITLE_OWNERSHIP");
 for(stage=1;stage<=5;++stage){
  mvdm_host_wow32_test_reset_case();mdi=mvdm_host_wow32_test_mdi_input();memset(&create,0,sizeof(create));
  create.lpszClass="outer";create.lpszName="outer title";create.lpCreateParams=&mdi;
  mvdm_host_wow32_test_words.ExStyle=WS_EX_MDICHILD;mvdm_host_wow32_test_fail_at=stage;value=mvdm_host_wow32_test_make_message(&create,WM_CREATE,0);
  ok=WM32Create(&value);wow_message_unwind32(&value);mvdm_host_wow32_test_expect(!ok,"NESTED_CREATE_REJECTION");
  if(ok){value.fThunk=FALSE;(void)WM32Create(&value);}
  mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign,"NESTED_CREATE_ROLLBACK");
 }
 for(mode=0;mode<4;++mode){
  PCREATESTRUCT16 guest_create;PMDICREATESTRUCT16 guest_mdi;
  mvdm_host_wow32_test_reset_case();mdi=mvdm_host_wow32_test_mdi_input();memset(&create,0,sizeof(create));
  create.lpszClass="outer";create.lpszName="outer title";create.lpCreateParams=&mdi;
  mvdm_host_wow32_test_words.ExStyle=WS_EX_MDICHILD;value=mvdm_host_wow32_test_make_message(&create,WM_CREATE,0);
  mvdm_host_wow32_test_expect(WM32Create(&value) && mvdm_host_wow32_test_owned()==5,"NESTED_NORMAL_CONSTRUCT");
  guest_create=mvdm_host_wow32_test_guest_pointer(value.Parm16.WndProc.lParam);guest_mdi=mvdm_host_wow32_test_guest_pointer(guest_create->vpCreateParams);
  if(mode==1)guest_mdi->vpszTitle=mvdm_host_wow32_test_allocate_guest(32,3);
  if(mode==2){mvdm_host_wow32_test_words.ExStyle=0;value.pww=NULL;mvdm_host_wow32_test_dead_window=TRUE;}
  if(mode==3){foreign=mvdm_host_wow32_test_allocate_guest(sizeof(MDICREATESTRUCT16),3);guest_create->vpCreateParams=foreign;}
  value.fThunk=FALSE;mvdm_host_wow32_test_expect(WM32Create(&value) && !mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign,"NESTED_CAPTURED_OWNERSHIP");
 }
 mvdm_host_wow32_test_reset_case();memset(&create,0,sizeof(create));create.lpszClass="outer";create.lpszName="title";
 value=mvdm_host_wow32_test_make_message(&create,WM_CREATE,0);value.pww=NULL;mvdm_host_wow32_test_dead_window=TRUE;
 __try { ok=WM32Create(&value); }
 __finally { wow_message_unwind32(&value); }
 mvdm_host_wow32_test_expect(!ok && !mvdm_host_wow32_test_owned(),"CREATE_DEAD_WINDOW_ROLLBACK");
}
static void mvdm_host_wow32_test_map_cases(void){
 MSGPARAMEX value;WM32MSGPARAMEX reverse;DWORD pointer;BOOL free_pointer;
 mvdm_host_wow32_test_reset_case();memset(&value,0,sizeof(value));value.Parm16.WndProc.wMsg=WM_SETTEXT;
 value.Parm16.WndProc.lParam=MVDM_HOST_WOW32_TEST_TEXT_FAR;mvdm_host_wow32_test_map_fail=1;
 mvdm_host_wow32_test_expect(ThunkWMMsg16(&value) && value.lParam==(LONG)mvdm_host_wow32_test_text && !mvdm_host_wow32_test_map_live,"MAP_FAILURE_TEXT");
 reverse=mvdm_host_wow32_test_make_message((void *)value.lParam,WM_SETTEXT,0);reverse.lpfnM32=WM32SetText;
 mvdm_host_wow32_test_expect(WM32SetText(&reverse) &&
  !strcmp(mvdm_host_wow32_test_guest_pointer(reverse.Parm16.WndProc.lParam),mvdm_host_wow32_test_text),"MAP_FALLBACK_RECEIVE");
 reverse.fThunk=FALSE;mvdm_host_wow32_test_expect(WM32SetText(&reverse) && !mvdm_host_wow32_test_owned(),"MAP_FALLBACK_OWNED_RELEASE");
 wow_message_unwind32(&reverse);mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign,"MAP_FALLBACK_RELEASE_ONCE");
 UnThunkWMMsg16(&value);mvdm_host_wow32_test_expect(mvdm_host_wow32_test_flat_release==1 && !mvdm_host_wow32_test_map_live,"MAP_FALLBACK_RELEASE");
 mvdm_host_wow32_test_reset_case();memset(&value,0,sizeof(value));value.Parm16.WndProc.wMsg=WM_SETTEXT;
 mvdm_host_wow32_test_expect(ThunkWMMsg16(&value) && !value.lParam && !gParamMap.pHead && !mvdm_host_wow32_test_map_allocations,"MAP_NULL_ENTRY");
 UnThunkWMMsg16(&value);
 mvdm_host_wow32_test_reset_case();memset(&value,0,sizeof(value));value.Parm16.WndProc.wMsg=WM_SETTEXT;value.Parm16.WndProc.lParam=MVDM_HOST_WOW32_TEST_TEXT_FAR;
 mvdm_host_wow32_test_expect(ThunkWMMsg16(&value) && mvdm_host_wow32_test_map_live==1,"MAP_NORMAL_CONSTRUCT");
 reverse=mvdm_host_wow32_test_make_message((void *)value.lParam,WM_SETTEXT,0);reverse.lpfnM32=WM32SetText;
 mvdm_host_wow32_test_expect(WM32SetText(&reverse) && reverse.Parm16.WndProc.lParam==MVDM_HOST_WOW32_TEST_TEXT_FAR,"MAP_BORROW_IDENTITY");
 reverse.fThunk=FALSE;mvdm_host_wow32_test_expect(WM32SetText(&reverse) && mvdm_host_wow32_test_map_live==1 && !mvdm_host_wow32_test_owned(),"MAP_BORROW_RETURN");
 wow_message_unwind32(&reverse);mvdm_host_wow32_test_expect(mvdm_host_wow32_test_map_live==1 && !mvdm_host_wow32_test_owned(),"MAP_BORROW_RELEASE_ONCE");
 UnThunkWMMsg16(&value);mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_map_live && !gParamMap.pHead,"MAP_NORMAL_RELEASE");
 mvdm_host_wow32_test_reset_case();pointer=(DWORD)AddParamMap((DWORD)mvdm_host_wow32_test_text,MVDM_HOST_WOW32_TEST_TEXT_FAR);mvdm_host_wow32_test_relocated=1;
 mvdm_host_wow32_test_expect(ParamMapUpdateNode(pointer,PARAM_32,NULL)==mvdm_host_wow32_test_moved_text && GetParam16(pointer)==MVDM_HOST_WOW32_TEST_TEXT_FAR,"MAP_ORIGINAL_MOVEMENT");
 mvdm_host_wow32_test_expect(DeleteParamMap(MVDM_HOST_WOW32_TEST_TEXT_FAR,PARAM_16,NULL),"MAP_ALIAS_RELEASE");
 mvdm_host_wow32_test_expect(DeleteParamMap((DWORD)mvdm_host_wow32_test_moved_text,PARAM_32,&free_pointer) && !mvdm_host_wow32_test_map_live,"MAP_MOVED_RELEASE");
}
static void mvdm_host_wow32_test_adjacent_cases(void){
 HLP help={16,{0}};WM32MSGPARAMEX value;MSG msg={0};unsigned stage;char name[8]="format";
 for(stage=0;stage<2;++stage){
  mvdm_host_wow32_test_reset_case();mvdm_host_wow32_test_fail_at=stage;value=mvdm_host_wow32_test_make_message(&msg,WM_GETDLGCODE,0);
  if(stage)mvdm_host_wow32_test_expect(!WM32GetDlgCode(&value) && !mvdm_host_wow32_test_owned(),"DLGCODE_FAILURE");
  else {mvdm_host_wow32_test_expect(WM32GetDlgCode(&value),"DLGCODE_CONSTRUCT");value.fThunk=FALSE;mvdm_host_wow32_test_expect(WM32GetDlgCode(&value) && !mvdm_host_wow32_test_owned(),"DLGCODE_RELEASE");}
 }
 for(stage=0;stage<2;++stage){
  mvdm_host_wow32_test_reset_case();mvdm_host_wow32_test_fail_at=stage;value=mvdm_host_wow32_test_make_message(name,WM_ASKCBFORMATNAME,8);
  if(stage)mvdm_host_wow32_test_expect(!WM32AskCBFormatName(&value) && !mvdm_host_wow32_test_owned(),"ASKFORMAT_FAILURE");
  else {mvdm_host_wow32_test_expect(WM32AskCBFormatName(&value),"ASKFORMAT_CONSTRUCT");value.fThunk=FALSE;mvdm_host_wow32_test_expect(WM32AskCBFormatName(&value) && !mvdm_host_wow32_test_owned(),"ASKFORMAT_RELEASE");}
 }
 mvdm_host_wow32_test_reset_case();value=mvdm_host_wow32_test_make_message(&help,WM_WINHELP,0);value.lpfnM32=WM32WinHelp;mvdm_host_wow32_test_fail_at=1;
 mvdm_host_wow32_test_expect(WM32WinHelp(&value) && !value.Parm16.WndProc.lParam && !value.dwParam && !mvdm_host_wow32_test_owned(),"WINHELP_FAILURE_HANDLE");
 mvdm_host_wow32_test_reset_case();value=mvdm_host_wow32_test_make_message(&help,WM_WINHELP,0);value.lpfnM32=WM32WinHelp;
 mvdm_host_wow32_test_expect(WM32WinHelp(&value) && mvdm_host_wow32_test_owned()==1,"WINHELP_CONSTRUCT");value.fThunk=FALSE;
 mvdm_host_wow32_test_expect(WM32WinHelp(&value) && !mvdm_host_wow32_test_owned(),"WINHELP_RELEASE");
}
static int mvdm_host_wow32_test_fault_filter(DWORD code){return code==mvdm_host_wow32_test_fault_code ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;}
#ifdef TRANSACTION_GROUP
static void mvdm_host_wow32_test_heap_transactions(void){
 static const struct {LPFNM32 function;UINT message,count;BOOL line;} cases[]={
  {WM32GetText,WM_GETTEXT,8,FALSE},{WM32GetDlgCode,WM_GETDLGCODE,0,FALSE},
  {WM32AskCBFormatName,WM_ASKCBFORMATNAME,8,FALSE},{WM32DropObject,WM_QUERYDROPOBJECT,0,FALSE},
  {WM32EMGetRect,EM_GETRECT,0,FALSE},{WM32EMSetRect,EM_SETRECT,0,FALSE},
  {WM32EMReplaceSel,EM_REPLACESEL,0,FALSE},{WM32EMGetLine,EM_GETLINE,0,TRUE},
  {WM32EMSetTabStops,EM_SETTABSTOPS,2,FALSE},{WM32CBAddString,CB_ADDSTRING,0,FALSE},
  {WM32CBGetLBText,CB_GETLBTEXT,0,FALSE},{WM32CBGetDropDownControlRect,CB_GETDROPPEDCONTROLRECT,0,FALSE},
  {WM32LBGetText,LB_GETTEXT,0,FALSE},{WM32LBDir,LB_DIR,0,FALSE},
  {WM32LBGetSelItems,LB_GETSELITEMS,2,FALSE},{WM32LBSetTabStops,LB_SETTABSTOPS,2,FALSE},
  {WM32LBGetItemRect,LB_GETITEMRECT,0,FALSE},{WM32LBAddString,LB_ADDSTRING,0,FALSE},
  {WM32msgSHAREVIOLATION,0xc001,0,FALSE}};
 unsigned i,mode,family_before=0;BYTE payload[256];WM32MSGPARAMEX value;BOOL constructed,trapped;
 {
  NMHDR notify={0};DWORD cursor;wow_message_stack scope;
  mvdm_host_wow32_test_reset_case();cursor=mvdm_host_wow32_test_task.vpStack;notify.code=(UINT)-2;
  value=mvdm_host_wow32_test_make_message(&notify,WM_NOTIFY,0);value.lpfnM32=WM32Notify;value.fFree=TRUE;
  mvdm_host_wow32_test_expect(WM32Notify(&value) && value.dwTmp[1]==sizeof(notify),"TRANSACTION_NOTIFY_STACK_SIZE");
  value.fThunk=FALSE;
  mvdm_host_wow32_test_expect(WM32Notify(&value) && mvdm_host_wow32_test_task.vpCBStack==cursor && !mvdm_host_wow32_test_task.cStackAlloc16,"TRANSACTION_NOTIFY_RETURN");
  wow_message_unwind32(&value);
  mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_bad_foreign && !mvdm_host_wow32_test_release_calls,"TRANSACTION_NOTIFY_NO_HEAP_FREE");
  mvdm_host_wow32_test_reset_case();wow_message_stack_enter(&scope);cursor=mvdm_host_wow32_test_task.vpCBStack;
  value=mvdm_host_wow32_test_make_message(&notify,WM_NOTIFY,0);value.lpfnM32=WM32Notify;
  mvdm_host_wow32_test_expect(WM32Notify(&value),"TRANSACTION_NOTIFY_CONSTRUCT");
  wow_message_finish32(&value,&scope);
  mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_bad_foreign && !mvdm_host_wow32_test_release_calls && mvdm_host_wow32_test_task.vpCBStack==cursor && !mvdm_host_wow32_test_task.cStackAlloc16,"TRANSACTION_NOTIFY_ABORT");
  mvdm_host_wow32_test_reset_case();value=mvdm_host_wow32_test_make_message(&notify,WM_COPYDATA,0);value.lpfnM32=WM32CopyData;
  value.dwTmp[1]=(DWORD)&notify;
  wow_message_unwind32(&value);
  mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_bad_foreign && !mvdm_host_wow32_test_release_calls,"TRANSACTION_COPYDATA_BORROWED_POINTER");
  printf("NOTIFY_STACK normal=1 abort=1 copydata=1 errors=%u\n",mvdm_host_wow32_test_failures);
 }
 for(i=0;i<ARRAYCOUNT(cases);++i)for(mode=0;mode<5;++mode){
  if(!mode)family_before=mvdm_host_wow32_test_failures;
  mvdm_host_wow32_test_reset_case();memset(payload,0,sizeof(payload));memcpy(payload,"abc",4);
  if(cases[i].line)*(WORD *)payload=8;
  value=mvdm_host_wow32_test_make_message(payload,cases[i].message,cases[i].count);value.lpfnM32=cases[i].function;
  if(mode==4){
   mvdm_host_wow32_test_fault_at=1;trapped=FALSE;
   __try{__try{(void)cases[i].function(&value);}__finally{wow_message_unwind32(&value);}}
   __except(mvdm_host_wow32_test_fault_filter(GetExceptionCode())){trapped=TRUE;}
   mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign,"TRANSACTION_HEAP_PRECALL_COPY_ABORT");
   printf("TRANSACTION_FAMILY index=%u message=%04X modes=5 errors=%u copy_fault=%u\n",i,cases[i].message,mvdm_host_wow32_test_failures-family_before,trapped);
   continue;
  }
  if(mode==0)mvdm_host_wow32_test_fail_at=1;
  constructed=cases[i].function(&value);
  if(mode==0){mvdm_host_wow32_test_expect(!constructed && !mvdm_host_wow32_test_owned(),"TRANSACTION_OOM");continue;}
  mvdm_host_wow32_test_expect(constructed && mvdm_host_wow32_test_owned()==1,"TRANSACTION_HEAP_CONSTRUCT");
  if(mode==1){
   SetLastError(0x4471);wow_message_unwind32(&value);wow_message_unwind32(&value);
   mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign && GetLastError()==0x4471,"TRANSACTION_HEAP_ABORT");
  }else{
   value.fThunk=FALSE;value.lReturn=3;
   if(mode==3){mvdm_host_wow32_test_copyout_fault=TRUE;mvdm_host_wow32_test_fault_at=1;mvdm_host_wow32_test_fault_step=0;}
   trapped=FALSE;
   __try{__try{cases[i].function(&value);}__finally{wow_message_unwind32(&value);}}
   __except(mvdm_host_wow32_test_fault_filter(GetExceptionCode())){trapped=TRUE;}
   if(mode==2)mvdm_host_wow32_test_expect(!trapped,"TRANSACTION_NORMAL_UNTHUNK");
   mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign,"TRANSACTION_COPYBACK_ABORT");
  }
 }
 /* Distinguish an output copy that has already written from a map failure.
  * Abort cleanup may free its key, but must never replay or undo the copy. */
 mvdm_host_wow32_test_reset_case();memset(payload,0x55,sizeof(payload));
 value=mvdm_host_wow32_test_make_message(payload,WM_GETTEXT,8);value.lpfnM32=WM32GetText;
 mvdm_host_wow32_test_expect(WM32GetText(&value),"TRANSACTION_PARTIAL_COPY_CONSTRUCT");
 memcpy(mvdm_host_wow32_test_guest_pointer(value.Parm16.WndProc.lParam),"abc",4);
 value.fThunk=FALSE;value.lReturn=3;mvdm_host_wow32_test_copyout_fault=TRUE;trapped=FALSE;
 __try{__try{WM32GetText(&value);}__finally{wow_message_unwind32(&value);}}
 __except(mvdm_host_wow32_test_fault_filter(GetExceptionCode())){trapped=TRUE;}
 mvdm_host_wow32_test_expect(trapped && payload[0]=='a' && payload[1]==0x55 && !mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign,
  "TRANSACTION_PARTIAL_COPY_RELEASE_ONLY");
}
static void mvdm_host_wow32_test_create_transactions(void){
 unsigned nested,stage;CREATESTRUCT create;MDICREATESTRUCT mdi;WM32MSGPARAMEX value;BOOL trapped;
 for(stage=1;stage<=3;++stage){
  mvdm_host_wow32_test_reset_case();mdi=mvdm_host_wow32_test_mdi_input();value=mvdm_host_wow32_test_make_message(&mdi,WM_MDICREATE,0);value.lpfnM32=WM32MDICreate;
  mvdm_host_wow32_test_fault_at=stage;trapped=FALSE;
  __try{(void)WM32MDICreate(&value);}
  __except(mvdm_host_wow32_test_fault_filter(GetExceptionCode())){trapped=TRUE;}
  mvdm_host_wow32_test_expect(trapped && !mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign,"TRANSACTION_MDI_COPY_ABORT");
 }
 for(nested=0;nested<2;++nested)for(stage=1;stage<=(nested ? 6u : 3u);++stage){
  mvdm_host_wow32_test_reset_case();mdi=mvdm_host_wow32_test_mdi_input();memset(&create,0,sizeof(create));create.lpszClass="outer";create.lpszName="title";
  if(nested){mvdm_host_wow32_test_words.ExStyle=WS_EX_MDICHILD;create.lpCreateParams=&mdi;}
  value=mvdm_host_wow32_test_make_message(&create,WM_CREATE,0);value.lpfnM32=WM32Create;mvdm_host_wow32_test_fault_at=stage;trapped=FALSE;
  __try{__try{(void)WM32Create(&value);}__finally{wow_message_unwind32(&value);}}
  __except(mvdm_host_wow32_test_fault_filter(GetExceptionCode())){trapped=TRUE;}
  mvdm_host_wow32_test_expect(trapped && !mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign,nested ? "TRANSACTION_NESTED_COPY_ABORT" : "TRANSACTION_CREATE_COPY_ABORT");
 }
 /* A completed free which escapes must not be repeated; remaining owners drain. */
 mvdm_host_wow32_test_reset_case();mdi=mvdm_host_wow32_test_mdi_input();value=mvdm_host_wow32_test_make_message(&mdi,WM_MDICREATE,0);value.lpfnM32=WM32MDICreate;
 mvdm_host_wow32_test_expect(WM32MDICreate(&value),"TRANSACTION_MDI_CONSTRUCT");mvdm_host_wow32_test_release_fault_at=1;value.fThunk=FALSE;trapped=FALSE;
 __try{__try{WM32MDICreate(&value);}__finally{wow_message_unwind32(&value);}}
 __except(mvdm_host_wow32_test_fault_filter(GetExceptionCode())){trapped=TRUE;}
 mvdm_host_wow32_test_expect(trapped && !mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign,"TRANSACTION_RELEASE_ESCAPE");
}
static void mvdm_host_wow32_test_text_owner_cases(void){
 unsigned mode; WM32MSGPARAMEX v;BOOL trapped;
 for(mode=0;mode<6;mode++){
  mvdm_host_wow32_test_reset_case();v=mvdm_host_wow32_test_make_message(mode==0 ? NULL : mvdm_host_wow32_test_text,WM_SETTEXT,0);
  v.lpfnM32=WM32SetText;trapped=FALSE;
  if(mode==1)mvdm_host_wow32_test_fail_at=1;
  if(mode==2)mvdm_host_wow32_test_fault_at=1;
  if(mode==3)mvdm_host_wow32_test_release_fault_at=1;
  __try{
   __try{
    BOOL ok=WM32SetText(&v);
    mvdm_host_wow32_test_expect(ok==(mode!=1),"TEXT_BUILD");
    if(ok && mode!=4){v.fThunk=FALSE;WM32SetText(&v);}
   }__finally{wow_message_unwind32(&v);}
  }__except(mvdm_host_wow32_test_fault_filter(GetExceptionCode())){trapped=TRUE;}
  mvdm_host_wow32_test_expect(trapped==(mode==2 || mode==3) && !mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign,"TEXT_OWNERSHIP");
 }
}

static void mvdm_host_wow32_test_global_transactions(void){
 unsigned family,mode;BYTE payload[sizeof(PAINTSTRUCT)]={0};WM32MSGPARAMEX value;BOOL trapped,help;
 *(WORD *)payload=16;
 for(family=0;family<3;++family)for(mode=0;mode<3;++mode){
  help=family==2;
  mvdm_host_wow32_test_reset_case();value=mvdm_host_wow32_test_make_message(payload,help ? WM_WINHELP : (family==1 ? WM_PAINTCLIPBOARD : WM_SIZECLIPBOARD),0);
  mvdm_host_wow32_test_slots[0].kind=2; /* A successful allocation must not return handle 1. */
  value.lpfnM32=help ? WM32WinHelp : WM32SizeClipBoard;trapped=FALSE;
  if(mode==0)mvdm_host_wow32_test_fault_at=1;
  __try{__try{
   mvdm_host_wow32_test_expect(value.lpfnM32(&value),"TRANSACTION_GLOBAL_CONSTRUCT");
   if(!help)value.Parm16.WndProc.lParam=1;
   if(mode==2){value.fThunk=FALSE;value.lpfnM32(&value);}
  }__finally{wow_message_unwind32(&value);}}
  __except(mvdm_host_wow32_test_fault_filter(GetExceptionCode())){trapped=TRUE;}
  mvdm_host_wow32_test_expect((mode!=0 || trapped) && !mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign && !mvdm_host_wow32_test_native_locks,"TRANSACTION_GLOBAL_LOCKED_ABORT");
  if(mode==0)mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_global_locks && !mvdm_host_wow32_test_foreground_calls,"TRANSACTION_NO_EXTRA_LOCK_OR_ACTIVATION");
  if(mode==1 && !help)mvdm_host_wow32_test_expect(mvdm_host_wow32_test_global_locks==1 && mvdm_host_wow32_test_global_unlocks==1,"TRANSACTION_UNLOCKED_HANDLE_RELEASE");
  if(help)mvdm_host_wow32_test_expect(mvdm_host_wow32_test_foreground_calls==(mode==2 ? 1u : 0u),"TRANSACTION_WINHELP_NORMAL_ACTIVATION_ONLY");
 }
}
static void mvdm_host_wow32_test_cbt_transactions(void){
 unsigned mode;CREATESTRUCT create;CBT_CREATEWND cbt;HOOKSTATEDATA hook={1};BOOL trapped;DWORD cursor;
 for(mode=0;mode<4;++mode){
  mvdm_host_wow32_test_reset_case();memset(&create,0,sizeof(create));create.lpszClass="outer";create.lpszName="title";
  cbt.lpcs=&create;cbt.hwndInsertAfter=NULL;mvdm_host_wow32_test_task.vpCBStack=0;cursor=mvdm_host_wow32_test_task.vpCBStack;trapped=FALSE;
  mvdm_host_wow32_test_post_callback_fault=mode==3;mvdm_host_wow32_test_callback_fault=mode==0;mvdm_host_wow32_test_callback_reject=mode==1;
  __try{(void)ThunkCbtHook(HCBT_CREATEWND,1,(LONG)&cbt,&hook);}
  __except(mvdm_host_wow32_test_fault_filter(GetExceptionCode())){trapped=TRUE;}
  mvdm_host_wow32_test_post_callback_fault=FALSE;
  mvdm_host_wow32_test_expect((trapped==(mode==0 || mode==3)) && !mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_bad_foreign,"TRANSACTION_CBT_ABORT");
  if(mode==2)mvdm_host_wow32_test_expect(HIWORD(mvdm_host_wow32_test_task.vpCBStack)==HIWORD(mvdm_host_wow32_test_task.vpStack) && !mvdm_host_wow32_test_task.cStackAlloc16,"CBT_SUCCESS_REFRESH");
  if(mode!=2)mvdm_host_wow32_test_expect(mvdm_host_wow32_test_task.vpCBStack==cursor && (mvdm_host_wow32_test_task.cStackAlloc16==0),"TRANSACTION_CBT_FAILED_STACK");
 }
}

static void mvdm_host_wow32_test_common_dialog_transactions(void){
 mvdm_host_wow32_test_common_dialog_input info={0};unsigned before=mvdm_host_wow32_test_failures,mode;DWORD old;BOOL caught;
 NMHDR note={0}; note.code=(UINT)-2;
 aw32Msg[WM_NOTIFY].lpfnM32=WM32Notify;
 for(mode=0;mode<7;mode++){
  mvdm_host_wow32_test_reset_case();old=mvdm_host_wow32_test_task.vpCBStack;caught=FALSE;mvdm_host_wow32_test_callback_count=0;
  mvdm_host_wow32_test_callback_fault=(mode==1||mode==4);mvdm_host_wow32_test_callback_reject=(mode==2||mode==5);
  if(mode==6)mvdm_host_wow32_test_fail_at=1;
  __try{
   (void)WCD32CommonDialogProc((HWND)1,(mode<3||mode==6)?msgSHAREVIOLATION:WM_NOTIFY,0,(mode<3||mode==6)?(LPARAM)"input":(LPARAM)&note,&info,1);
  }__except(GetExceptionCode()==mvdm_host_wow32_test_fault_code?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=TRUE;}
  mvdm_host_wow32_test_expect(caught==mvdm_host_wow32_test_callback_fault,"common exception");
  mvdm_host_wow32_test_expect(mvdm_host_wow32_test_callback_count==(mode==6?0u:1u),"common callback count");
  mvdm_host_wow32_test_expect(mvdm_host_wow32_test_allocations==(mode<3||mode==6?1u:0u) && !mvdm_host_wow32_test_owned(),"common heap");
  mvdm_host_wow32_test_expect(mvdm_host_wow32_test_task.vpCBStack==(mode==3?mvdm_host_wow32_test_task.vpStack:old),"common cursor");
  mvdm_host_wow32_test_expect(mvdm_host_wow32_test_task.cStackAlloc16==0,"common count");
 }
 printf("COMMON_DIALOG modes=7 errors=%u guest_proof=0\n",mvdm_host_wow32_test_failures-before);
}

static void mvdm_host_wow32_test_stack_transactions(void){
 mvdm_host_wow32_test_common_dialog_input info={WOWCD_ISCHOOSEFONT,0};
 wow_message_stack scope;DWORD old;mvdm_host_wow32_test_ptd_value other;unsigned mode;
 for(mode=0;mode<2;++mode){
  DWORD flags;mvdm_host_wow32_test_reset_case();mvdm_host_wow32_test_task.cStackAlloc16=mode;
  ++mvdm_host_wow32_test_scenarios;flags=mvdm_host_wow32_test_task.dwFlags;old=mvdm_host_wow32_test_task.vpCBStack;SetLastError(0x4498);
  mvdm_host_wow32_test_expect(WCD32CommonDialogProc((HWND)1,msgWOWCHOOSEFONT,0,0,&info,1)==FALSE &&
   mvdm_host_wow32_test_task.vpCBStack==old && mvdm_host_wow32_test_task.cStackAlloc16==(INT)mode && mvdm_host_wow32_test_task.dwFlags==flags && !mvdm_host_wow32_test_owned() && !mvdm_host_wow32_test_allocations &&
   GetLastError()==0x4498,"TRANSACTION_COMMDLG_FILTER_UNCHANGED");
 }
 mvdm_host_wow32_test_reset_case();mvdm_host_wow32_test_current_task=NULL;
 SetLastError(0x4497);wow_message_stack_enter(&scope);
 mvdm_host_wow32_test_expect(!scope.task && !scope.cursor && !scope.allocations && !scope.task16 &&
  !scope.completed && GetLastError()==0x4497,"TRANSACTION_STACK_NO_TASK_ENTER");
 wow_message_stack_leave(&scope,TRUE);
 mvdm_host_wow32_test_expect(GetLastError()==0x4497,"TRANSACTION_STACK_NO_TASK_EXIT");
 for(mode=0;mode<7;++mode){
  mvdm_host_wow32_test_reset_case();old=mvdm_host_wow32_test_task.vpCBStack;wow_message_stack_enter(&scope);(void)stackalloc16(8);
  if(mode==0)scope.completed=TRUE;
  if(mode==1)mvdm_host_wow32_test_task.dwFlags|=0x80;
  if(mode==2){mvdm_host_wow32_test_task.dwFlags|=TDF_IGNOREINPUT;mvdm_host_wow32_test_task.cStackAlloc16=0;}
  if(mode==3){mvdm_host_wow32_test_worker_live=FALSE;mvdm_host_wow32_test_current_task=(PTD)(ULONG_PTR)1;}
  if(mode==4){other=mvdm_host_wow32_test_task;mvdm_host_wow32_test_current_task=&other;}
  if(mode==5)++mvdm_host_wow32_test_task.htask16;
  if(mode==6)scope.completed=TRUE;
  SetLastError(0x4499);wow_message_stack_leave(&scope,mode==6);
  mvdm_host_wow32_test_expect(GetLastError()==0x4499,"TRANSACTION_STACK_ERROR_PRESERVED");
  if(mode==1 || mode==2 || mode==6)mvdm_host_wow32_test_expect(mvdm_host_wow32_test_task.vpCBStack==old,"TRANSACTION_STACK_FAILURE_RESTORE");
  else mvdm_host_wow32_test_expect(mvdm_host_wow32_test_task.vpCBStack!=old,"TRANSACTION_STACK_NORMAL_OR_FOREIGN_UNCHANGED");
  if(mode==2)mvdm_host_wow32_test_expect(mvdm_host_wow32_test_task.cStackAlloc16==0 && (mvdm_host_wow32_test_task.dwFlags & TDF_IGNOREINPUT),"TRANSACTION_SIGNAL_FLAGS_RETAINED");
  if(mode==1)mvdm_host_wow32_test_expect(mvdm_host_wow32_test_task.dwFlags & 0x80,"TRANSACTION_OTHER_FLAGS_RETAINED");
 }
 /* A balanced first allocation refreshes the selector checked by W32HungAppNotifyThread. */
 mvdm_host_wow32_test_reset_case();mvdm_host_wow32_test_task.vpCBStack=0;mvdm_host_wow32_test_notification_fault=FALSE;
 mvdm_host_wow32_test_expect(fixture_notification_current(NULL,EM_SCROLLCARET,0,0)==0 &&
  HIWORD(mvdm_host_wow32_test_task.vpCBStack)==HIWORD(mvdm_host_wow32_test_task.vpStack) && !mvdm_host_wow32_test_task.cStackAlloc16,"TRANSACTION_NORMAL_NATIVE_BYPASS");
 mvdm_host_wow32_test_reset_case();mvdm_host_wow32_test_task.vpCBStack=0;
 mvdm_host_wow32_test_expect(fixture_notification_omitted(NULL,EM_SCROLLCARET,0,0)==0 &&
  HIWORD(mvdm_host_wow32_test_task.vpCBStack)!=HIWORD(mvdm_host_wow32_test_task.vpStack) && !mvdm_host_wow32_test_task.cStackAlloc16,"TRANSACTION_NATIVE_BYPASS_OMISSION_CONTROL");
 mvdm_host_wow32_test_reset_case();old=mvdm_host_wow32_test_task.vpCBStack;mvdm_host_wow32_test_notification_fault=TRUE;
 __try{fixture_notification_current(NULL,EM_SCROLLCARET,0,0);}
 __except(mvdm_host_wow32_test_fault_filter(GetExceptionCode())){}
 mvdm_host_wow32_test_expect(mvdm_host_wow32_test_task.vpCBStack==old && !mvdm_host_wow32_test_task.cStackAlloc16,"TRANSACTION_NATIVE_BYPASS_FAILURE");mvdm_host_wow32_test_notification_fault=FALSE;
 mvdm_host_wow32_test_reset_case();{wow_message_stack inner;old=mvdm_host_wow32_test_task.vpCBStack;wow_message_stack_enter(&scope);(void)stackalloc16(8);
  wow_message_stack_enter(&inner);(void)stackalloc16(8);wow_message_stack_leave(&inner,FALSE);
  mvdm_host_wow32_test_expect(mvdm_host_wow32_test_task.vpCBStack==inner.cursor,"TRANSACTION_NESTED_STACK_INNER");wow_message_stack_leave(&scope,FALSE);
  mvdm_host_wow32_test_expect(mvdm_host_wow32_test_task.vpCBStack==old,"TRANSACTION_NESTED_STACK_OUTER");}
 mvdm_host_wow32_test_reset_case();{WM32MSGPARAMEX value=mvdm_host_wow32_test_make_message("text",WM_GETTEXT,8);value.lpfnM32=WM32GetText;
  mvdm_host_wow32_test_expect(WM32GetText(&value),"TRANSACTION_TERMINAL_CONSTRUCT");mvdm_host_wow32_test_worker_live=FALSE;mvdm_host_wow32_test_current_task=(PTD)(ULONG_PTR)1;
  wow_message_unwind32(&value);mvdm_host_wow32_test_expect(!value.dwTmp[2] && !mvdm_host_wow32_test_release_calls && mvdm_host_wow32_test_owned()==1,"TRANSACTION_TERMINAL_ABANDON_NOT_FALSE_FREE");}
 mvdm_host_wow32_test_reset_case();
}
static void mvdm_host_wow32_test_hook_completion_probe(void) {
 unsigned family,mode;BOOL trapped;DWORD cursor;HOOKSTATEDATA hook={1,WH_JOURNALPLAYBACK};
 for(family=0;family<2;++family)for(mode=0;mode<4;++mode) {
  MOUSEHOOKSTRUCT mouse={0};EVENTMSG event={0};mvdm_host_wow32_test_reset_case();cursor=mvdm_host_wow32_test_task.vpCBStack;trapped=FALSE;
  mvdm_host_wow32_test_callback_reject=mode==1;mvdm_host_wow32_test_callback_fault=mode==2;mvdm_host_wow32_test_fault_at=mode==3 ? (family ? 2:1):0;
  __try {if(family) (void)ThunkMouseHook(0,0,&mouse,&hook);else (void)ThunkJournalHook(0,0,&event,&hook);}
  __except(mvdm_host_wow32_test_fault_filter(GetExceptionCode())) {trapped=TRUE;}
  mvdm_host_wow32_test_expect(trapped==(mode>=2),"HOOK_COMPLETION_EXCEPTION");
  mvdm_host_wow32_test_expect((mvdm_host_wow32_test_task.vpCBStack==cursor)==(mode!=0),"HOOK_COMPLETION_CURSOR");
  printf("HOOK_COMPLETION family=%u mode=%u trapped=%u restored=%u\n",family,mode,trapped,mvdm_host_wow32_test_task.vpCBStack==cursor);
 }
}

static void mvdm_host_wow32_test_transaction_group(void){
 unsigned before=mvdm_host_wow32_test_failures;
 mvdm_host_wow32_test_hook_completion_probe();
 mvdm_host_wow32_test_heap_transactions();mvdm_host_wow32_test_create_transactions();mvdm_host_wow32_test_text_owner_cases();mvdm_host_wow32_test_global_transactions();mvdm_host_wow32_test_cbt_transactions();
 /* All fourteen delegated heap families share the same original call scratch. */
 mvdm_host_wow32_test_expect(mvdm_host_wow32_test_failures==before,"TRANSACTION_CONTROL_ABORT");
 mvdm_host_wow32_test_stack_transactions();
 printf("TRANSACTION_GROUP errors=%u heap_families=19 nested=1 global_locks=1 stack=1 cbt=1 guest_proof=0\n",mvdm_host_wow32_test_failures-before);
}
#endif

static void mvdm_host_wow32_test_combo_dir_cases(void){
 unsigned mode,before=mvdm_host_wow32_test_failures;MSGPARAMEX value;BOOL trapped;
 for(mode=0;mode<4;++mode){
  mvdm_host_wow32_test_reset_case();memset(&value,0,sizeof(value));
  value.Parm16.WndProc.wMsg=OLDCB_DIR;value.Parm16.WndProc.lParam=MVDM_HOST_WOW32_TEST_TEXT_FAR;
  value.lpfnUnThunk16=UnThunkCBMsg16;
  if(mode>=2)mvdm_host_wow32_test_expect(AddParamMap((DWORD)mvdm_host_wow32_test_text,MVDM_HOST_WOW32_TEST_TEXT_FAR)!=NULL,"COMBO_OUTER_MAP");
  if(mode==1)mvdm_host_wow32_test_map_fail=1;
  if(mode==3)mvdm_host_wow32_test_fault_at=2; /* GETPSZ succeeds; nested map refresh raises. */
  trapped=FALSE;
  __try {
   __try {
    mvdm_host_wow32_test_expect(ThunkCBMsg16(&value),"COMBO_DIR_CONSTRUCT");
    mvdm_host_wow32_test_expect(value.lParam==(LONG)mvdm_host_wow32_test_text,"COMBO_DIR_POINTER");
    value.uMsg=WM_NULL;value.lParam=0; /* Actual hook output may replace both. */
    UnThunkCBMsg16(&value);
   } __finally { wow_message_unwind16(&value); }
  } __except(mvdm_host_wow32_test_fault_filter(GetExceptionCode())) {trapped=TRUE;}
  mvdm_host_wow32_test_expect(trapped==(mode==3),"COMBO_DIR_EXCEPTION");
  mvdm_host_wow32_test_expect(mvdm_host_wow32_test_map_live==(mode>=2?1u:0u),"COMBO_DIR_MAP_OWNER");
  if(mode>=2){
   mvdm_host_wow32_test_expect(gParamMap.pHead&&gParamMap.pHead->dwRefCount==1,"COMBO_OUTER_REFERENCE");
   DeleteParamMap(MVDM_HOST_WOW32_TEST_TEXT_FAR,PARAM_16,NULL);
  }
  mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_map_live&&!gParamMap.pHead,"COMBO_DIR_RELEASE");
 }
 printf("COMBO_DIR modes=4 errors=%u exact_functions=2 guest_proof=0\n",mvdm_host_wow32_test_failures-before);
}

#ifdef TRANSACTION_GROUP
static void mvdm_host_wow32_test_reverse_cbt(void){
 HOOKSTATEDATA hook={0};VPVOID key;PCBT_CREATEWND16 packet;volatile BOOL caught=FALSE;
 mvdm_host_wow32_test_reset_case();mvdm_host_wow32_test_dialog_convert_reject=FALSE;
 key=malloc16(sizeof(*packet));packet=mvdm_host_wow32_test_guest_pointer(key);
 packet->vpcs=7;packet->hwndInsertAfter=11;
 mvdm_host_wow32_test_expect(ThunkCbtHook16(HCBT_SETFOCUS,8,0,&hook)==5,"CBT_REVERSE_NO_BUFFER");
 mvdm_host_wow32_test_expect(ThunkCbtHook16(HCBT_CREATEWND,8,key,&hook)==5 && packet->hwndInsertAfter==15,"CBT_REVERSE_COPYBACK");
 packet->hwndInsertAfter=11;mvdm_host_wow32_test_callback_fault=TRUE;
 __try{(void)ThunkCbtHook16(HCBT_CREATEWND,8,key,&hook);}
 __except(GetExceptionCode()==mvdm_host_wow32_test_fault_code?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=TRUE;}
 mvdm_host_wow32_test_expect(caught && packet->hwndInsertAfter==11 && mvdm_host_wow32_test_owned()==1,"CBT_REVERSE_UNWIND");
 mvdm_host_wow32_test_callback_fault=FALSE;free16(key);
}
static void mvdm_host_wow32_test_dialog_transactions(void){
 unsigned mode,before=mvdm_host_wow32_test_failures;DWORD cursor;BOOL trapped;LONG result;char output[16];
  for(mode=0;mode<5;++mode){
   mvdm_host_wow32_test_reset_case();mvdm_host_wow32_test_words.vpfnDlgProc=1;cursor=mvdm_host_wow32_test_task.vpCBStack;
   aw32Msg[WM_GETTEXT].lpfnM32=WM32GetText;
   mvdm_host_wow32_test_callback_fault=mode==1 || mode==3;mvdm_host_wow32_test_callback_reject=mode==4;
   mvdm_host_wow32_test_task.dwWOWCompatFlags=(mode==2 || mode==3)?WOWCF_DSBASEDSTRINGPOINTERS:0;
   result=-1;trapped=FALSE;
   __try {
     result=W32Win16DlgProcEx((HWND)1,WM_GETTEXT,sizeof(output),(LONG)output,mvdm_host_wow32_test_words.vpfnDlgProc,&mvdm_host_wow32_test_words);
   } __except(GetExceptionCode()==mvdm_host_wow32_test_fault_code?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){trapped=TRUE;}
   mvdm_host_wow32_test_expect(trapped==mvdm_host_wow32_test_callback_fault,"DIALOG_EXCEPTION_PROPAGATION");
   if(!trapped)mvdm_host_wow32_test_expect(result==0,"DIALOG_NORMAL_RESULT");
   mvdm_host_wow32_test_expect(mvdm_host_wow32_test_owned()==0,"DIALOG_HEAP_LIFETIME");
   if(mode==3)mvdm_host_wow32_test_expect(mvdm_host_wow32_test_task.vpCBStack==cursor,"DIALOG_ABORT_STACK");
   mvdm_host_wow32_test_expect(!mvdm_host_wow32_test_bad_map&&!mvdm_host_wow32_test_bad_foreign,"DIALOG_NO_INVALID_RELEASE");
   printf("DIALOG_ENTRY original=0 mode=%u trapped=%u live=%u restored=%u\n",mode,trapped,mvdm_host_wow32_test_owned(),mvdm_host_wow32_test_task.vpCBStack==cursor);
  }
  for(mode=0;mode<3;++mode){
   ISDIALOGMESSAGE16 args={1,0x10002000u};
   mvdm_host_wow32_test_reset_case();memset(&mvdm_host_wow32_test_dialog_input,0,sizeof(mvdm_host_wow32_test_dialog_input));
   mvdm_host_wow32_test_dialog_input.message=WM_SETTEXT;mvdm_host_wow32_test_dialog_input.hwnd=1;mvdm_host_wow32_test_dialog_input.lParam=MVDM_HOST_WOW32_TEST_TEXT_FAR;
   aw32Msg[WM_SETTEXT].lpfnM32=WM32SetText;
   mvdm_host_wow32_test_dialog_native_calls=0;mvdm_host_wow32_test_dialog_native_fault=mode==1;mvdm_host_wow32_test_dialog_convert_reject=mode==2;
   trapped=FALSE;result=-1;
   __try {
     result=WU32IsDialogMessage(&args);
   } __except(GetExceptionCode()==mvdm_host_wow32_test_fault_code?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){trapped=TRUE;}
   mvdm_host_wow32_test_expect(trapped==(mode==1),"ISDIALOG_EXCEPTION_PROPAGATION");
   mvdm_host_wow32_test_expect(mvdm_host_wow32_test_dialog_native_calls==(mode==2?0u:1u),"ISDIALOG_FAILED_CONVERSION");
   mvdm_host_wow32_test_expect(mvdm_host_wow32_test_map_live==0,"ISDIALOG_MAP_LIFETIME");
   if(!trapped)mvdm_host_wow32_test_expect(result==(mode==2?0:1),"ISDIALOG_RESULT");
   printf("ISDIALOG_ENTRY original=0 mode=%u trapped=%u live=%u calls=%u\n",mode,trapped,mvdm_host_wow32_test_map_live,mvdm_host_wow32_test_dialog_native_calls);
  }
 printf("DIALOG_GROUP errors=%u original_control=0 guest_proof=0\n",mvdm_host_wow32_test_failures-before);
}
#endif

#ifdef TRANSACTION_GROUP
#include "compat/include/wow_window_procedure_entry.h"
/* Before template conversion, the guest procedure must become a native entry. */
static BOOL mvdm_host_wow32_test_reject_entry;
static DWORD mvdm_host_wow32_test_requested_procedure;
WNDPROC WINAPI wow_window_entry_for_guest(const wow_window_dispatch_target *target){
 mvdm_host_wow32_test_expect(target->wow_encoded && target->callback==(wow_window_callback)W32Win16DlgProcEx,"dialog callback owner");
 mvdm_host_wow32_test_requested_procedure=target->procedure;
 return mvdm_host_wow32_test_reject_entry ? NULL : (WNDPROC)(ULONG_PTR)0x12345678;
}
#define DWORD32(v) (v)
#include "message_construction_marker.h"
static ULONG mvdm_host_wow32_test_dialog_entry(DWORD proc,BOOL modal){
 struct {DWORD f4;BOOL f7;} args={proc,modal}, *parg16=&args;
 WNDPROC vpDlgProc=NULL;
#include "message_construction_dialog.h"
 return vpDlgProc ? (ULONG)vpDlgProc : 7; /* Continued to template conversion. */
}
#undef DWORD32
static void mvdm_host_wow32_test_dialog_creation(void){
 unsigned before=mvdm_host_wow32_test_failures;
 unsigned high,modal;
 for(modal=0;modal<2;++modal){
  mvdm_host_wow32_test_requested_procedure=0;
  mvdm_host_wow32_test_expect(mvdm_host_wow32_test_dialog_entry(0,modal)==7 && !mvdm_host_wow32_test_requested_procedure,"absent dialog procedure");
  for(high=0;high<4;++high){
   DWORD proc=(high<<30)|0x12371234u;
   mvdm_host_wow32_test_reject_entry=FALSE;
   mvdm_host_wow32_test_expect(mvdm_host_wow32_test_dialog_entry(proc,modal)==0x12345678u &&
          mvdm_host_wow32_test_requested_procedure==(0xd2311234u|(high<<17)),"dialog procedure encoding");
   mvdm_host_wow32_test_reject_entry=TRUE;
   mvdm_host_wow32_test_expect(mvdm_host_wow32_test_dialog_entry(proc,modal)==(modal?(ULONG)-1:0),"dialog entry allocation failure");
  }
 }
 printf("DIALOG_CREATION cases=18 errors=%u\n",mvdm_host_wow32_test_failures-before);
}
#endif
int main(void){
 mvdm_host_wow32_test_get_text_cases();mvdm_host_wow32_test_mdi_cases();mvdm_host_wow32_test_map_cases();mvdm_host_wow32_test_adjacent_cases();mvdm_host_wow32_test_reset_case();
 mvdm_host_wow32_test_combo_dir_cases();
#ifdef TRANSACTION_GROUP
 mvdm_host_wow32_test_dialog_creation();
 mvdm_host_wow32_test_transaction_group();
 mvdm_host_wow32_test_reverse_cbt();mvdm_host_wow32_test_dialog_transactions();mvdm_host_wow32_test_common_dialog_transactions();
#endif
 printf("MESSAGE_CONSTRUCTION failures=%u scenarios=%u abi=%zu scratch_offset=%zu scratch_slots=%zu parm=%zu\n",
  mvdm_host_wow32_test_failures,mvdm_host_wow32_test_scenarios,sizeof(WM32MSGPARAMEX),offsetof(WM32MSGPARAMEX,dwTmp),
  sizeof(((WM32MSGPARAMEX *)0)->dwTmp)/sizeof(DWORD),sizeof(PARM16));
 return mvdm_host_wow32_test_failures ? 1 : 0;
}
