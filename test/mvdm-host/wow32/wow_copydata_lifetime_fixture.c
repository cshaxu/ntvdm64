/* Exact selected original functions/cases; fake allocation service only.
 * This is supplementary fault/ownership evidence, not guest or USER proof. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
/* Same effective x86 convention as original FASTCALL under /Gz. */
#define FASTCALL __stdcall
typedef WORD HAND16, HMEM16, HWND16;
typedef DWORD VPVOID;
#define GlobalLock16 WOWGlobalLockSize16
#define GlobalUnlockFree16 WOWGlobalUnlockFree16
typedef struct { struct { WORD hwnd,wMsg,wParam,hInst; LONG lParam; } WndProc;
    struct { SHORT nCode,wParam; DWORD lParam; } HookProc; } PARM16;
typedef struct { int iClass; } WW, *PWW;
typedef struct _WM32MSGPARAMEX {
    HWND hwnd; UINT uMsg,uParam; LONG lParam; PARM16 Parm16;
    BOOL fThunk; DWORD dwParam; BOOL fFree; DWORD dwTmp[4]; PWW pww; LONG lReturn;
    BOOL (FASTCALL *lpfnM32)(struct _WM32MSGPARAMEX *);
} WM32MSGPARAMEX,*LPWM32MSGPARAMEX;
typedef struct _MSGPARAMEX {
    PARM16 Parm16; HWND hwnd; UINT uMsg,uParam; LONG lParam,lReturn;
    VOID (FASTCALL *lpfnUnThunk16)(struct _MSGPARAMEX *);
    PWW pww; int iMsgThunkClass,iClass;
    union { struct { DWORD header,data,flags; } copydata;
        DWORD ownershipFlags; } MsgBuffer[1];
    BOOL fThunkFailed;
} MSGPARAMEX,*LPMSGPARAMEX;
typedef struct { DWORD dwData,cbData,lpData; } COPYDATASTRUCT16,*PCOPYDATASTRUCT16;
typedef struct _CPDATA { struct _CPDATA *Next; HAND16 To_hwnd,From_hwnd; DWORD Mem16,Mem32,Flags; } CPDATA,*PCPDATA;
typedef struct { WORD hwnd,message,wParam; LONG lParam; } CWPSTRUCT16,*PCWPSTRUCT16;
typedef struct { WORD hwnd,message,wParam; LONG lParam; DWORD time; struct { SHORT x,y; } pt; } MSG16,*PMSG16;
typedef struct { DWORD Proc16; HHOOK hHook; } HOOKSTATEDATA,*LPHOOKSTATEDATA;
typedef DWORD *PVPVOID;
static BOOL fThunkDDEmsg=TRUE;
static unsigned mvdm_host_wow32_test_hook_mode,mvdm_host_wow32_test_hook_depth;
static DWORD mvdm_host_wow32_test_fail_release;
static BOOL mvdm_host_wow32_test_fail_final;
static BOOL mvdm_host_wow32_test_hook_cwp;
static BOOL mvdm_host_wow32_test_selector_checks;
static CWPSTRUCT mvdm_host_wow32_test_cwp_input;
static MSG mvdm_host_wow32_test_filter_input;
static PCPDATA pCPDataFirst;
static unsigned mvdm_host_wow32_test_errors,mvdm_host_wow32_test_attempt,mvdm_host_wow32_test_fail_at,mvdm_host_wow32_test_live,mvdm_host_wow32_test_scenarios;
static unsigned mvdm_host_wow32_test_posted,mvdm_host_wow32_test_normal_unthunks,mvdm_host_wow32_test_callbacks;
static BYTE mvdm_host_wow32_test_guest_stack[4096];
static BOOL mvdm_host_wow32_test_copy_fault;
static void *mvdm_host_wow32_test_revoke_header;
static struct { void *pointer; DWORD far_value; } mvdm_host_wow32_test_allocations[64];
static COPYDATASTRUCT16 mvdm_host_wow32_test_input16;
static COPYDATASTRUCT16 mvdm_host_wow32_test_embedded16;
static BYTE mvdm_host_wow32_test_input_bytes[8]={1,2,3,4,5,6,7,8};
#define MVDM_HOST_WOW32_TEST_CHECK(x) do { if(!(x)){++mvdm_host_wow32_test_errors;printf("FAIL line=%d %s\n",__LINE__,#x);} } while(0)
#define THUNKMSG TRUE
#define UNTHUNKMSG FALSE
#define COPYDATA_16 1
#define GETHWND16(x) ((WORD)(ULONG_PTR)(x))
#define HWND32(x) ((HWND)(ULONG_PTR)(WORD)(x))
#define INT32(x) ((INT)(SHORT)(x))
#define LOGDEBUG(level,args) ((void)0)
#define WOW32ASSERT(x) ((void)0)
#define WOW32ASSERTMSG(x,s) ((void)0)
#define WOWCLASS_NOTHUNK 255
#define WOWCLASS_UNKNOWN 0
#define WOWCLASS_WIN16 1
static void *mvdm_host_wow32_test_allocate(DWORD bytes,BOOL guest) {
    unsigned i;
    if(++mvdm_host_wow32_test_attempt==mvdm_host_wow32_test_fail_at)return NULL;
    for(i=0;i<64;i++)if(!mvdm_host_wow32_test_allocations[i].pointer){
        mvdm_host_wow32_test_allocations[i].pointer=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,bytes);
        mvdm_host_wow32_test_allocations[i].far_value=guest?0x10000000u+i*0x10000u:0;
        if(mvdm_host_wow32_test_allocations[i].pointer)++mvdm_host_wow32_test_live;
        return mvdm_host_wow32_test_allocations[i].pointer;
    }
    MVDM_HOST_WOW32_TEST_CHECK(FALSE);return NULL;
}
static void free_w(void *pointer) {
    unsigned i;
    for(i=0;i<64;i++)if(mvdm_host_wow32_test_allocations[i].pointer==pointer&&pointer){
        HeapFree(GetProcessHeap(),0,pointer);mvdm_host_wow32_test_allocations[i].pointer=NULL;--mvdm_host_wow32_test_live;
        if(!mvdm_host_wow32_test_live&&mvdm_host_wow32_test_fail_final){mvdm_host_wow32_test_fail_final=FALSE;RaiseException(0xe0420961,0,0,NULL);}return;
    }
    MVDM_HOST_WOW32_TEST_CHECK(FALSE);
}
static void *malloc_w(DWORD bytes){return mvdm_host_wow32_test_allocate(bytes,FALSE);}
static VPVOID GlobalAllocLock16(UINT flags,DWORD bytes,HAND16 *handle) {
    DWORD old;
    if(mvdm_host_wow32_test_revoke_header){MVDM_HOST_WOW32_TEST_CHECK(VirtualProtect(mvdm_host_wow32_test_revoke_header,4096,PAGE_NOACCESS,&old));mvdm_host_wow32_test_revoke_header=NULL;}
    void *pointer=mvdm_host_wow32_test_allocate(bytes,TRUE);unsigned i;(void)flags;
    for(i=0;i<64;i++)if(pointer&&mvdm_host_wow32_test_allocations[i].pointer==pointer){*handle=(WORD)(i+1);return mvdm_host_wow32_test_allocations[i].far_value;}
    return 0;
}
static void *mvdm_host_wow32_test_guest_pointer(DWORD value) {
    if(value>=0x04000000u && value<0x04000000u+sizeof(mvdm_host_wow32_test_guest_stack))
        return mvdm_host_wow32_test_guest_stack+(value-0x04000000u);
    unsigned i;
    if(value==0x01000000u)return &mvdm_host_wow32_test_input16;
    if(value==0x02000000u)return mvdm_host_wow32_test_input_bytes;
    if(value==0x03000000u)return &mvdm_host_wow32_test_embedded16;
    for(i=0;i<64;i++)if(mvdm_host_wow32_test_allocations[i].pointer&&mvdm_host_wow32_test_allocations[i].far_value==value)return mvdm_host_wow32_test_allocations[i].pointer;
    return NULL;
}
static HMEM16 WINAPI GlobalUnlockFree16(VPVOID value){
    free_w(mvdm_host_wow32_test_guest_pointer(value));
    if(mvdm_host_wow32_test_fail_release==value){mvdm_host_wow32_test_fail_release=0;RaiseException(0xe0420960,0,0,NULL);}
    return 0;
}
static void mvdm_host_wow32_test_copy_bytes(void *to,const void *from,SIZE_T bytes){if(mvdm_host_wow32_test_copy_fault)RaiseException(0xe0420950,0,0,NULL);memcpy(to,from,bytes);}
#undef RtlCopyMemory
#define RtlCopyMemory mvdm_host_wow32_test_copy_bytes
#define GETMISCPTR(v,p) ((p)=(v)?mvdm_host_wow32_test_guest_pointer((DWORD)(v)):NULL)
#define FREEMISCPTR(p) ((void)(p))
#define FREEVDMPTR(p) ((void)(p))
#define FLUSHVDMPTR(v,n,p) ((void)(p))
#define STOREWORD(d,v) (*(WORD *)&(d)=(WORD)(v))
#define STORELONG(d,v) (*(LONG *)&(d)=(LONG)(v))
#define FETCHWORD(v) ((WORD)(v))
#define FETCHLONG(v) ((LONG)(v))
#define FETCHSHORT(v) ((SHORT)(v))
#define RET_HOOKPROC 1
#define OLDCB_DIR (WM_USER+5)
#define TDF_INITCALLBACKSTACK 1u
#define TDF_IGNOREINPUT 2u
typedef struct mvdm_host_wow32_test_task_tag {DWORD vpCBStack,dwFlags;WORD htask16;DWORD vpStack;INT cStackAlloc16;} mvdm_host_wow32_test_task_data,*PTD;
#include "compat/xp-abi/wow_message_lifetime.h"
static mvdm_host_wow32_test_task_data mvdm_host_wow32_test_task={0,0,1,0};
#define CURRENTPTD() (&mvdm_host_wow32_test_task)
BOOL WINAPI wow_user_worker_active(void){return TRUE;}
/* Other finalizer families are outside this COPYDATA fixture. Fail closed
 * if one is ever called; address comparisons are not a mock behavior pass. */
BOOL FASTCALL WM32Create(LPWM32MSGPARAMEX p){(void)p;MVDM_HOST_WOW32_TEST_CHECK(FALSE);return FALSE;}
BOOL FASTCALL WM32MDICreate(LPWM32MSGPARAMEX p){(void)p;MVDM_HOST_WOW32_TEST_CHECK(FALSE);return FALSE;}
BOOL FASTCALL WM32SizeClipBoard(LPWM32MSGPARAMEX p){(void)p;MVDM_HOST_WOW32_TEST_CHECK(FALSE);return FALSE;}
BOOL FASTCALL WM32WinHelp(LPWM32MSGPARAMEX p){(void)p;MVDM_HOST_WOW32_TEST_CHECK(FALSE);return FALSE;}
BOOL FASTCALL WM32SetText(LPWM32MSGPARAMEX p){(void)p;MVDM_HOST_WOW32_TEST_CHECK(FALSE);return FALSE;}
BOOL FASTCALL WM32CBDir(LPWM32MSGPARAMEX p){(void)p;MVDM_HOST_WOW32_TEST_CHECK(FALSE);return FALSE;}
VOID FASTCALL UnThunkCBMsg16(LPMSGPARAMEX p){(void)p;MVDM_HOST_WOW32_TEST_CHECK(FALSE);}
static VPVOID WINAPI GlobalLock16(HMEM16 handle,LPDWORD size){(void)handle;(void)size;MVDM_HOST_WOW32_TEST_CHECK(FALSE);return 0;}
BOOL FASTCALL WM32CopyData(LPWM32MSGPARAMEX);
BOOL FASTCALL ThunkWMMsg16(LPMSGPARAMEX);
VOID FASTCALL UnThunkWMMsg16(LPMSGPARAMEX);
static VOID FASTCALL mvdm_host_wow32_test_count_normal_unthunk(LPMSGPARAMEX p);
typedef struct { WORD f1,f2,f3; LONG f4; } POSTAPPMESSAGE16,*PPOSTAPPMESSAGE16;
typedef void *PVDMFRAME;
#define GETARGPTR(frame,size,arg) ((arg)=(PPOSTAPPMESSAGE16)(frame))
#define FREEARGPTR(arg) ((void)(arg))
#define THREADID32(mvdm_host_wow32_test_task) ((DWORD)(mvdm_host_wow32_test_task))
#define WORD32(value) ((UINT)(WORD)(value))
#define LONG32(value) ((LONG)(value))
#define MSG16NEEDSTHUNKING(p) ((p)->iClass!=WOWCLASS_NOTHUNK)
#define RETURN(value) return (value)
static BOOL mvdm_host_wow32_test_fake_post(DWORD thread,UINT message,WPARAM wp,LPARAM lp){
    MVDM_HOST_WOW32_TEST_CHECK(thread==7);++mvdm_host_wow32_test_posted;
    if(message==WM_COPYDATA){
        MSG queued; BOOL result;
        PeekMessage(&queued,NULL,0,0,PM_NOREMOVE);
        result=PostThreadMessageA(GetCurrentThreadId(),message,wp,lp);
        MVDM_HOST_WOW32_TEST_CHECK(!result&&GetLastError()==ERROR_MESSAGE_SYNC_ONLY);
        return result;
    }
    MVDM_HOST_WOW32_TEST_CHECK(message==WM_USER+2&&wp==3&&lp==4);return TRUE;
}
#undef PostThreadMessage
#define PostThreadMessage mvdm_host_wow32_test_fake_post
LONG ThunkCallWndProcHook(INT,LONG,LPCWPSTRUCT,LPHOOKSTATEDATA);
LONG ThunkMsgFilterHook(INT,LONG,LPMSG,LPHOOKSTATEDATA);
static VPVOID malloc16(DWORD bytes){HAND16 handle;return GlobalAllocLock16(0,bytes,&handle);}
#define free16 GlobalUnlockFree16
/* Both XP stack allocation and release bodies are extracted unchanged. */
#define stackfree16(vp,cb) StackFree16(cb)
static BOOL CallBack16(INT code,PARM16 *args,DWORD procedure,PVPVOID result);
static BOOL FASTCALL WM32NoThunking(LPWM32MSGPARAMEX p){(void)p;return TRUE;}
static struct { BOOL (FASTCALL *lpfnM32)(LPWM32MSGPARAMEX); } aw32Msg[WM_USER];
static PWW FindPWW(HWND window){(void)window;return NULL;}
static INT GetIClass(PWW words,HWND window){(void)words;(void)window;MVDM_HOST_WOW32_TEST_CHECK(FALSE);return 0;}
#define GETICLASS(words,window) GetIClass(words,window)
static BOOL (FASTCALL *apfnThunkMsg16[])(LPMSGPARAMEX)={ThunkWMMsg16,ThunkWMMsg16};
static VOID (FASTCALL *apfnUnThunkMsg16[])(LPMSGPARAMEX)={mvdm_host_wow32_test_count_normal_unthunk,mvdm_host_wow32_test_count_normal_unthunk};
#include <dde.h>
typedef LPSTR LPSZ;
typedef WORD HTASK16;
typedef DWORD VPMSG16;
typedef struct { DWORD dwTimerProc32; } *PTMR;
#define FindTimer16(h,t,id) ((void)(h),(void)(t),(void)(id),(PTMR)NULL)
#define GETVDMPTR(v,n,p) ((p)=(PMSG16)(v))
#define WM_SYSTIMER 0x118
#define UINT32(v) ((UINT)(v))
#define GETPSZPTR(v,p) ((p)=(LPSZ)(v))
#define FREEPSZPTR(v) ((void)(v))
#define AddParamMap(a,b) (a)
#define SetParamRefCount(v,t,n) ((void)(v))
static struct { INT nCode; LONG wParam,lParam; } vHookParams;
static INT viCurrentHookStateDataIndex;
static BOOL fWhoCalled;
#include "compat/wow/wow_thunk_provider_interface.h"
static int mvdm_host_wow32_test_next_mode,mvdm_host_wow32_test_next_calls;
static LONG mvdm_host_wow32_test_next_hook(HHOOK handle,INT code,LONG wp,LONG lp) {
    (void)handle;(void)code;(void)wp;(void)lp;
    ++mvdm_host_wow32_test_next_calls;
    if(mvdm_host_wow32_test_next_mode==1) RaiseException(0xe0420962,0,0,NULL);
    return 17;
}
#define CallNextHookEx mvdm_host_wow32_test_next_hook
static LONG WINAPI WowOriginalStdHookProc(INT code,LONG wp,LONG lp,INT slot) {
    return ThunkMsgFilterHook(code,wp,(LPMSG)lp,(LPHOOKSTATEDATA)slot);
}
#include "copydata_exact_body.h"

static LONG mvdm_host_wow32_test_filter_dispatch(INT code,LONG wp,LPMSG msg,LPHOOKSTATEDATA hook) {
    return WU32StdHookProc(code,wp,(LONG)msg,(INT)hook);
}
static ULONG mvdm_host_wow32_test_queue_dispatch(unsigned owner);
static unsigned mvdm_host_wow32_test_queue_mode,mvdm_host_wow32_test_queue_depth,mvdm_host_wow32_test_queue_calls;
static BOOL mvdm_host_wow32_test_queue_expected;
static ULONG putmsg16(DWORD guest,LPMSG message){
    BOOL entering=fThunkDDEmsg;
    (void)guest;(void)message;++mvdm_host_wow32_test_queue_calls;
    MVDM_HOST_WOW32_TEST_CHECK(entering==mvdm_host_wow32_test_queue_expected);
    if(!mvdm_host_wow32_test_queue_depth&&mvdm_host_wow32_test_queue_mode==2){
        ++mvdm_host_wow32_test_queue_depth;mvdm_host_wow32_test_queue_expected=TRUE;
        MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_queue_dispatch(0)==1234&&fThunkDDEmsg==entering);
        mvdm_host_wow32_test_queue_expected=FALSE;
        MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_queue_dispatch(2)==1234&&fThunkDDEmsg==entering);
        mvdm_host_wow32_test_queue_expected=entering;--mvdm_host_wow32_test_queue_depth;
    }
    if(mvdm_host_wow32_test_queue_mode==1)RaiseException(0xe0420952,0,0,NULL);
    return mvdm_host_wow32_test_queue_mode==3?0:1234;
}
#include "queue_selector_intervals.h"
/* Use the original mode owner from W32Dispatch for each nested USER thunk.
 * A normal conversion failure can reenter USER before the thunk returns. */
static ULONG mvdm_host_wow32_test_queue_dispatch(unsigned owner){
    wow_thunk_mode saved;
    ULONG result=0;
    wow_original_thunk_capture(&saved);
    __try {
        result=owner==0?queue_get_inner():queue_peek_inner(owner==1?PM_REMOVE:PM_NOREMOVE);
        if(mvdm_host_wow32_test_queue_mode==3)MVDM_HOST_WOW32_TEST_CHECK(fThunkDDEmsg==saved.thunk_dde);
    } __finally {wow_original_thunk_restore(&saved);}
    return result;
}
static VOID FASTCALL mvdm_host_wow32_test_count_normal_unthunk(LPMSGPARAMEX p){++mvdm_host_wow32_test_normal_unthunks;UnThunkWMMsg16(p);}
static BOOL CallBack16(INT code,PARM16 *args,DWORD procedure,PVPVOID result) {
    ++mvdm_host_wow32_test_callbacks;
    static DWORD outer_vp,outer_header;
    CWPSTRUCT16 *message=mvdm_host_wow32_test_guest_pointer(args->HookProc.lParam);
    COPYDATASTRUCT *copy;HOOKSTATEDATA hook={1};MSG different=mvdm_host_wow32_test_filter_input;
    MVDM_HOST_WOW32_TEST_CHECK(code==RET_HOOKPROC&&procedure==1&&message);
    if(mvdm_host_wow32_test_selector_checks)MVDM_HOST_WOW32_TEST_CHECK(fThunkDDEmsg==TRUE);
    if(message&&message->message==WM_COPYDATA){
        copy=mvdm_host_wow32_test_guest_pointer((DWORD)message->lParam);
        MVDM_HOST_WOW32_TEST_CHECK(copy&&copy->dwData==123&&copy->cbData==8&&
            !memcmp(mvdm_host_wow32_test_guest_pointer((DWORD)copy->lpData),mvdm_host_wow32_test_input_bytes,8));
        if(mvdm_host_wow32_test_hook_depth){
            MVDM_HOST_WOW32_TEST_CHECK((DWORD)message->lParam==outer_header);
            MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_hook_cwp?args->HookProc.lParam!=outer_vp:args->HookProc.lParam==outer_vp);
        }else{
            outer_vp=args->HookProc.lParam;outer_header=(DWORD)message->lParam;
            if(mvdm_host_wow32_test_hook_mode==3)RaiseException(0xe0420951,0,0,NULL);
            ++mvdm_host_wow32_test_hook_depth;
            if(mvdm_host_wow32_test_hook_mode==2){different.message=WM_APP+1;different.lParam=0;MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_filter_dispatch(0,0,&different,&hook));}
            if(mvdm_host_wow32_test_hook_mode==1||mvdm_host_wow32_test_hook_mode==2){
                if(mvdm_host_wow32_test_hook_cwp)MVDM_HOST_WOW32_TEST_CHECK(!ThunkCallWndProcHook(0,0,&mvdm_host_wow32_test_cwp_input,&hook));
                else MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_filter_dispatch(0,0,&mvdm_host_wow32_test_filter_input,&hook));
            }
            --mvdm_host_wow32_test_hook_depth;
            if(mvdm_host_wow32_test_selector_checks)MVDM_HOST_WOW32_TEST_CHECK(fThunkDDEmsg==TRUE);
            MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_guest_pointer(outer_header)==copy);
            if(mvdm_host_wow32_test_hook_mode==4||mvdm_host_wow32_test_hook_mode==10)message->hwnd=3; /* No native-pair lifetime for this replacement. */
        }
    }
    if(mvdm_host_wow32_test_hook_mode==8){mvdm_host_wow32_test_task.vpCBStack=0x04000010u;mvdm_host_wow32_test_fail_release=args->HookProc.lParam;}
    if(mvdm_host_wow32_test_hook_mode==10){mvdm_host_wow32_test_task.vpCBStack=0x04000010u;mvdm_host_wow32_test_fail_final=TRUE;}
    if(mvdm_host_wow32_test_hook_mode==9)mvdm_host_wow32_test_task.vpCBStack=0x04000010u;
    *result=0;return TRUE;
}
static void mvdm_host_wow32_test_reset(unsigned failure) {
    mvdm_host_wow32_test_task.vpCBStack=mvdm_host_wow32_test_task.vpStack=0x04000000u+sizeof(mvdm_host_wow32_test_guest_stack);
    mvdm_host_wow32_test_callbacks=mvdm_host_wow32_test_posted=mvdm_host_wow32_test_normal_unthunks=0;
    unsigned i;
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_live==0&&pCPDataFirst==NULL);
    for(i=0;i<64;i++)MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_allocations[i].pointer);
    mvdm_host_wow32_test_attempt=0;mvdm_host_wow32_test_fail_at=failure;mvdm_host_wow32_test_copy_fault=FALSE;++mvdm_host_wow32_test_scenarios;
    mvdm_host_wow32_test_input16.dwData=123;mvdm_host_wow32_test_input16.cbData=8;mvdm_host_wow32_test_input16.lpData=0x02000000u;
}
static WM32MSGPARAMEX mvdm_host_wow32_test_forward(COPYDATASTRUCT *input) {
    WM32MSGPARAMEX p={0};p.hwnd=(HWND)1;p.uParam=2;p.uMsg=WM_COPYDATA;p.lpfnM32=aw32Msg[WM_COPYDATA].lpfnM32;p.lParam=(LONG)input;p.fThunk=TRUE;p.fFree=TRUE;return p;
}
static MSGPARAMEX mvdm_host_wow32_test_reverse(void) {
    MSGPARAMEX p={0};p.Parm16.WndProc.hwnd=1;p.Parm16.WndProc.wParam=2;p.Parm16.WndProc.wMsg=WM_COPYDATA;p.Parm16.WndProc.lParam=0x01000000;return p;
}
int main(void) {
    unsigned failure;WM32MSGPARAMEX a,b;MSGPARAMEX x,y;DWORD protection;
    COPYDATASTRUCT *native=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    C_ASSERT(sizeof(void *)==4);
    if(!native)return 2;
    native->dwData=123;native->cbData=8;native->lpData=mvdm_host_wow32_test_input_bytes;
    aw32Msg[WM_COPYDATA].lpfnM32=WM32CopyData;
    mvdm_host_wow32_test_reset(0);a=mvdm_host_wow32_test_forward(native);mvdm_host_wow32_test_revoke_header=native;
    __try {MVDM_HOST_WOW32_TEST_CHECK(WM32CopyData(&a));wow_message_unwind32(&a);MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);}
    __except(GetExceptionCode()==EXCEPTION_ACCESS_VIOLATION?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){
        MVDM_HOST_WOW32_TEST_CHECK(FALSE);printf("PRE_REENTRY_HEADER_READ violation=1 rollback_live=%u\n",mvdm_host_wow32_test_live);
    }
    MVDM_HOST_WOW32_TEST_CHECK(VirtualProtect(native,4096,PAGE_READWRITE,&protection));
    {
        MSG16 input={0};MSG out;MSGPARAMEX plain={0},success={0},failed={0};
        mvdm_host_wow32_test_reset(0);input.message=WM_USER+1;input.wParam=0xffff;
        getmsg16((VPMSG16)&input,&out,&plain);
        MVDM_HOST_WOW32_TEST_CHECK(!plain.fThunkFailed && !out.hwnd && out.wParam==(WPARAM)-1);
        input.message=WM_COPYDATA;input.wParam=2;input.lParam=0x01000000;
        getmsg16((VPMSG16)&input,&out,&success);
        MVDM_HOST_WOW32_TEST_CHECK(!success.fThunkFailed && !out.hwnd && mvdm_host_wow32_test_live==3);
        wow_message_unwind16(&success);
        mvdm_host_wow32_test_reset(1);getmsg16((VPMSG16)&input,&out,&failed);
        MVDM_HOST_WOW32_TEST_CHECK(failed.fThunkFailed && !mvdm_host_wow32_test_live);
        wow_message_unwind16(&failed);
    }
    {POSTAPPMESSAGE16 args={7,WM_COPYDATA,3,0x01000000};
     mvdm_host_wow32_test_reset(0);MVDM_HOST_WOW32_TEST_CHECK(!WU32PostAppMessage(&args)&&mvdm_host_wow32_test_posted==1&&mvdm_host_wow32_test_normal_unthunks==1&&!mvdm_host_wow32_test_live&&!pCPDataFirst);
     mvdm_host_wow32_test_reset(0);args.f2=WM_USER+2;args.f4=4;
     MVDM_HOST_WOW32_TEST_CHECK(WU32PostAppMessage(&args)==TRUE&&mvdm_host_wow32_test_posted==1&&mvdm_host_wow32_test_normal_unthunks==1&&!mvdm_host_wow32_test_live);
    }
    for(failure=1;failure<=3;failure++){
        mvdm_host_wow32_test_reset(failure);a=mvdm_host_wow32_test_forward(native);
        __try{MVDM_HOST_WOW32_TEST_CHECK(!WM32CopyData(&a));}__finally{wow_message_unwind32(&a);}
        MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
        mvdm_host_wow32_test_reset(failure);x=mvdm_host_wow32_test_reverse();__try{(void)ThunkMsg16(&x);MVDM_HOST_WOW32_TEST_CHECK(x.fThunkFailed);}__finally{wow_message_unwind16(&x);}MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
    }
    mvdm_host_wow32_test_reset(0);x=mvdm_host_wow32_test_reverse();x.Parm16.WndProc.lParam=0;
    __try{ (void)ThunkMsg16(&x);MVDM_HOST_WOW32_TEST_CHECK(x.fThunkFailed); }
    __except(GetExceptionCode()==EXCEPTION_ACCESS_VIOLATION?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){MVDM_HOST_WOW32_TEST_CHECK(FALSE);}
    wow_message_unwind16(&x);MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
    mvdm_host_wow32_test_reset(0);mvdm_host_wow32_test_input16.lpData=0;x=mvdm_host_wow32_test_reverse();
    (void)ThunkMsg16(&x);MVDM_HOST_WOW32_TEST_CHECK(x.fThunkFailed);wow_message_unwind16(&x);MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
    mvdm_host_wow32_test_reset(0);a=mvdm_host_wow32_test_forward(native);MVDM_HOST_WOW32_TEST_CHECK(a.lpfnM32(&a)&&mvdm_host_wow32_test_live==3);
    a.fThunk=FALSE;MVDM_HOST_WOW32_TEST_CHECK(a.lpfnM32(&a)&&!mvdm_host_wow32_test_live&&!pCPDataFirst);
    wow_message_unwind32(&a);MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
    mvdm_host_wow32_test_reset(0);x=mvdm_host_wow32_test_reverse();MVDM_HOST_WOW32_TEST_CHECK(ThunkMsg16(&x)==(HWND)1&&mvdm_host_wow32_test_live==3);
    UnThunkWMMsg16(&x);MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
    wow_message_unwind16(&x);MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
    mvdm_host_wow32_test_reset(4);a=mvdm_host_wow32_test_forward(native);MVDM_HOST_WOW32_TEST_CHECK(WM32CopyData(&a)&&mvdm_host_wow32_test_attempt==3);
    MVDM_HOST_WOW32_TEST_CHECK(!memcmp(mvdm_host_wow32_test_guest_pointer(a.dwTmp[0]),mvdm_host_wow32_test_input_bytes,8));
    wow_message_unwind32(&a);MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
    mvdm_host_wow32_test_reset(4);x=mvdm_host_wow32_test_reverse();(void)ThunkMsg16(&x);MVDM_HOST_WOW32_TEST_CHECK(!x.fThunkFailed&&mvdm_host_wow32_test_attempt==3);
    MVDM_HOST_WOW32_TEST_CHECK(!memcmp(((COPYDATASTRUCT *)x.lParam)->lpData,mvdm_host_wow32_test_input_bytes,8));
    wow_message_unwind16(&x);MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
    mvdm_host_wow32_test_reset(0);a=mvdm_host_wow32_test_forward(native);MVDM_HOST_WOW32_TEST_CHECK(WM32CopyData(&a));MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_live==3&&pCPDataFirst&&!pCPDataFirst->Next);
    b=mvdm_host_wow32_test_forward(native);MVDM_HOST_WOW32_TEST_CHECK(WM32CopyData(&b));MVDM_HOST_WOW32_TEST_CHECK(b.Parm16.WndProc.lParam==a.Parm16.WndProc.lParam&&!b.dwParam);
    wow_message_unwind32(&b);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_live==3&&pCPDataFirst&&!pCPDataFirst->Next);
    MVDM_HOST_WOW32_TEST_CHECK(VirtualProtect(native,4096,PAGE_NOACCESS,&protection));
    SetLastError(321);wow_message_unwind32(&a);MVDM_HOST_WOW32_TEST_CHECK(GetLastError()==321&&!mvdm_host_wow32_test_live&&!pCPDataFirst);
    MVDM_HOST_WOW32_TEST_CHECK(VirtualProtect(native,4096,PAGE_READWRITE,&protection));
    wow_message_unwind32(&a);MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live);
    mvdm_host_wow32_test_reset(0);x=mvdm_host_wow32_test_reverse();MVDM_HOST_WOW32_TEST_CHECK(ThunkMsg16(&x)==(HWND)1&&!x.fThunkFailed&&mvdm_host_wow32_test_live==3);
    y=mvdm_host_wow32_test_reverse();MVDM_HOST_WOW32_TEST_CHECK(ThunkMsg16(&y)==(HWND)1&&!y.MsgBuffer->copydata.flags);wow_message_unwind16(&y);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_live==3&&pCPDataFirst&&!pCPDataFirst->Next);
    a=mvdm_host_wow32_test_forward((COPYDATASTRUCT *)x.lParam);MVDM_HOST_WOW32_TEST_CHECK(WM32CopyData(&a));MVDM_HOST_WOW32_TEST_CHECK(a.Parm16.WndProc.lParam==0x01000000&&!a.dwParam);
    wow_message_unwind32(&a);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_live==3&&pCPDataFirst&&!pCPDataFirst->Next);
    ((COPYDATASTRUCT *)x.lParam)->lpData=(void *)1; /* Release never rereads mutable header. */
    SetLastError(654);wow_message_unwind16(&x);MVDM_HOST_WOW32_TEST_CHECK(GetLastError()==654&&!mvdm_host_wow32_test_live&&!pCPDataFirst);wow_message_unwind16(&x);
    mvdm_host_wow32_test_reset(0);MVDM_HOST_WOW32_TEST_CHECK(CopyDataAddNode(1,2,98,98,0));
    MVDM_HOST_WOW32_TEST_CHECK(!CopyDataDeleteNode(1,2,99));
    MVDM_HOST_WOW32_TEST_CHECK(CopyDataDeleteNode(1,2,98)&&!mvdm_host_wow32_test_live&&!pCPDataFirst);
    a=mvdm_host_wow32_test_forward(native);mvdm_host_wow32_test_copy_fault=TRUE;
    __try{__try{(void)WM32CopyData(&a);MVDM_HOST_WOW32_TEST_CHECK(FALSE);}__finally{wow_message_unwind32(&a);}}__except(GetExceptionCode()==0xe0420950?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);}
    mvdm_host_wow32_test_reset(0);x=mvdm_host_wow32_test_reverse();mvdm_host_wow32_test_copy_fault=TRUE;
    __try{__try{(void)ThunkMsg16(&x);MVDM_HOST_WOW32_TEST_CHECK(FALSE);}__finally{wow_message_unwind16(&x);}}__except(GetExceptionCode()==0xe0420950?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);}
    mvdm_host_wow32_test_reset(0);native->cbData=0;a=mvdm_host_wow32_test_forward(native);MVDM_HOST_WOW32_TEST_CHECK(WM32CopyData(&a)&&mvdm_host_wow32_test_live==2);wow_message_unwind32(&a);
    mvdm_host_wow32_test_input16.cbData=0;x=mvdm_host_wow32_test_reverse();(void)ThunkMsg16(&x);MVDM_HOST_WOW32_TEST_CHECK(!x.fThunkFailed&&mvdm_host_wow32_test_live==2);wow_message_unwind16(&x);
    mvdm_host_wow32_test_reset(0);x=mvdm_host_wow32_test_reverse();x.Parm16.WndProc.hwnd=0;x.Parm16.WndProc.wMsg=WM_USER+2;MVDM_HOST_WOW32_TEST_CHECK(!ThunkMsg16(&x)&&!x.fThunkFailed);
    x=mvdm_host_wow32_test_reverse();x.Parm16.WndProc.hwnd=0;(void)ThunkMsg16(&x);MVDM_HOST_WOW32_TEST_CHECK(!x.fThunkFailed&&mvdm_host_wow32_test_live==3);wow_message_unwind16(&x);MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
    {COPYDATASTRUCT embedded={123,8,mvdm_host_wow32_test_input_bytes};
     mvdm_host_wow32_test_reset(0);native->cbData=sizeof(embedded);native->lpData=&embedded;
     a=mvdm_host_wow32_test_forward(native);MVDM_HOST_WOW32_TEST_CHECK(WM32CopyData(&a)&&mvdm_host_wow32_test_live==3);
     b=mvdm_host_wow32_test_forward(&embedded);MVDM_HOST_WOW32_TEST_CHECK(WM32CopyData(&b)&&mvdm_host_wow32_test_live==6&&(b.dwParam&WOW_COPY_HEADER));
     MVDM_HOST_WOW32_TEST_CHECK((DWORD)b.Parm16.WndProc.lParam!=a.dwTmp[0]);
     wow_message_unwind32(&b);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_live==3&&pCPDataFirst&&!pCPDataFirst->Next);wow_message_unwind32(&a);MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live);
     native->lpData=mvdm_host_wow32_test_input_bytes;
    }
    mvdm_host_wow32_test_reset(0);mvdm_host_wow32_test_embedded16.dwData=123;mvdm_host_wow32_test_embedded16.cbData=8;mvdm_host_wow32_test_embedded16.lpData=0x02000000u;
    mvdm_host_wow32_test_input16.cbData=sizeof(mvdm_host_wow32_test_embedded16);mvdm_host_wow32_test_input16.lpData=0x03000000u;
    x=mvdm_host_wow32_test_reverse();(void)ThunkMsg16(&x);MVDM_HOST_WOW32_TEST_CHECK(!x.fThunkFailed&&mvdm_host_wow32_test_live==3);
    y=mvdm_host_wow32_test_reverse();y.Parm16.WndProc.lParam=0x03000000u;(void)ThunkMsg16(&y);
    MVDM_HOST_WOW32_TEST_CHECK(!y.fThunkFailed&&mvdm_host_wow32_test_live==6&&(y.MsgBuffer->copydata.flags&WOW_COPY_HEADER));
    MVDM_HOST_WOW32_TEST_CHECK((DWORD)y.lParam!=x.MsgBuffer->copydata.data);
    wow_message_unwind16(&y);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_live==3&&pCPDataFirst&&!pCPDataFirst->Next);wow_message_unwind16(&x);MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live);
    native->cbData=8;
    mvdm_host_wow32_test_cwp_input.hwnd=(HWND)1;mvdm_host_wow32_test_cwp_input.message=WM_COPYDATA;mvdm_host_wow32_test_cwp_input.wParam=2;mvdm_host_wow32_test_cwp_input.lParam=(LPARAM)native;
    mvdm_host_wow32_test_filter_input.hwnd=(HWND)1;mvdm_host_wow32_test_filter_input.message=WM_COPYDATA;mvdm_host_wow32_test_filter_input.wParam=2;mvdm_host_wow32_test_filter_input.lParam=(LPARAM)native;
    {HOOKSTATEDATA hook={1};BOOL caught;
     mvdm_host_wow32_test_reset(0);mvdm_host_wow32_test_hook_cwp=TRUE;mvdm_host_wow32_test_hook_mode=1;MVDM_HOST_WOW32_TEST_CHECK(!ThunkCallWndProcHook(0,0,&mvdm_host_wow32_test_cwp_input,&hook));MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
     mvdm_host_wow32_test_reset(0);mvdm_host_wow32_test_hook_cwp=FALSE;mvdm_host_wow32_test_hook_mode=1;MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_filter_dispatch(0,0,&mvdm_host_wow32_test_filter_input,&hook));MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
     mvdm_host_wow32_test_reset(0);mvdm_host_wow32_test_hook_mode=2;MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_filter_dispatch(0,0,&mvdm_host_wow32_test_filter_input,&hook));MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
     mvdm_host_wow32_test_reset(0);mvdm_host_wow32_test_hook_mode=4;MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_filter_dispatch(0,0,&mvdm_host_wow32_test_filter_input,&hook));
     MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_filter_input.hwnd==(HWND)1&&!mvdm_host_wow32_test_live&&!pCPDataFirst);
     for(mvdm_host_wow32_test_hook_cwp=FALSE;mvdm_host_wow32_test_hook_cwp<=TRUE;++mvdm_host_wow32_test_hook_cwp){
        mvdm_host_wow32_test_reset(0);mvdm_host_wow32_test_hook_mode=3;caught=FALSE;
        __try{if(mvdm_host_wow32_test_hook_cwp)(void)ThunkCallWndProcHook(0,0,&mvdm_host_wow32_test_cwp_input,&hook);else (void)mvdm_host_wow32_test_filter_dispatch(0,0,&mvdm_host_wow32_test_filter_input,&hook);MVDM_HOST_WOW32_TEST_CHECK(FALSE);}
        __except(GetExceptionCode()==0xe0420951?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=TRUE;}
        MVDM_HOST_WOW32_TEST_CHECK(caught&&!mvdm_host_wow32_test_live&&!pCPDataFirst);
     }
     for(mvdm_host_wow32_test_hook_cwp=FALSE;mvdm_host_wow32_test_hook_cwp<=TRUE;++mvdm_host_wow32_test_hook_cwp){
        mvdm_host_wow32_test_reset(4);mvdm_host_wow32_test_hook_mode=0;
        if(mvdm_host_wow32_test_hook_cwp)MVDM_HOST_WOW32_TEST_CHECK(!ThunkCallWndProcHook(0,0,&mvdm_host_wow32_test_cwp_input,&hook));else MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_filter_dispatch(0,0,&mvdm_host_wow32_test_filter_input,&hook));
        /* CWP uses the original non-allocating stack; filter uses malloc16. */
        MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_attempt==(mvdm_host_wow32_test_hook_cwp?3u:4u)&&mvdm_host_wow32_test_callbacks==(mvdm_host_wow32_test_hook_cwp?1u:0u));
        MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst);
     }
    }
    {HOOKSTATEDATA hook={1};BOOL caught=FALSE;DWORD before;
     /* Fail during MSG16 release, during output cleanup, then allow normal completion. */
     mvdm_host_wow32_test_reset(0);mvdm_host_wow32_test_hook_mode=8;mvdm_host_wow32_test_hook_cwp=FALSE;before=mvdm_host_wow32_test_task.vpCBStack;fThunkDDEmsg=FALSE;
     __try{(void)mvdm_host_wow32_test_filter_dispatch(0,0,&mvdm_host_wow32_test_filter_input,&hook);}
     __except(GetExceptionCode()==0xe0420960?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=TRUE;}
     MVDM_HOST_WOW32_TEST_CHECK(caught&&!mvdm_host_wow32_test_fail_release&&!mvdm_host_wow32_test_live&&!pCPDataFirst&&!fThunkDDEmsg&&mvdm_host_wow32_test_task.vpCBStack==before);
     mvdm_host_wow32_test_reset(0);mvdm_host_wow32_test_hook_mode=10;caught=FALSE;
     __try{(void)mvdm_host_wow32_test_filter_dispatch(0,0,&mvdm_host_wow32_test_filter_input,&hook);}
     __except(GetExceptionCode()==0xe0420961?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=TRUE;}
     MVDM_HOST_WOW32_TEST_CHECK(caught&&!mvdm_host_wow32_test_fail_final&&!mvdm_host_wow32_test_live&&!pCPDataFirst&&!fThunkDDEmsg&&mvdm_host_wow32_test_task.vpCBStack==before);
     mvdm_host_wow32_test_reset(0);mvdm_host_wow32_test_hook_mode=9;MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_filter_dispatch(0,0,&mvdm_host_wow32_test_filter_input,&hook));
     MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst&&mvdm_host_wow32_test_task.vpCBStack==0x04000010u);
    }
    /* DIV-350: exercise the complete original filter owner, not an isolated
     * save/restore helper. COPYDATA services are doubles; the operation selector
     * is shared by DDE and must preserve the actual entering value on every
     * path, including nested calls of a different message family. */
    {HOOKSTATEDATA hook={1};unsigned entering,mode,selector_cases=0;BOOL caught;
     mvdm_host_wow32_test_selector_checks=TRUE;mvdm_host_wow32_test_hook_cwp=FALSE;
     for(entering=0;entering<=1;++entering)for(mode=0;mode<7;++mode){
        mvdm_host_wow32_test_reset(mode==5?1:0);mvdm_host_wow32_test_hook_mode=mode<5?mode:0;
        mvdm_host_wow32_test_copy_fault=mode==6;fThunkDDEmsg=(BOOL)entering;caught=FALSE;
        __try{MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_filter_dispatch(0,0,&mvdm_host_wow32_test_filter_input,&hook));}
        __except((GetExceptionCode()==0xe0420951||GetExceptionCode()==0xe0420950)?
                EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=TRUE;}
        MVDM_HOST_WOW32_TEST_CHECK(caught==(mode==3||mode==6));
        MVDM_HOST_WOW32_TEST_CHECK(fThunkDDEmsg==(BOOL)entering&&!mvdm_host_wow32_test_live&&!pCPDataFirst&&!mvdm_host_wow32_test_hook_depth);
        ++selector_cases;
     }
     mvdm_host_wow32_test_selector_checks=FALSE;
     printf("FILTER_SELECTOR cases=%u entry_values=2 modes=7 owner=projected errors=%u guest_proof=0\n",
         selector_cases,mvdm_host_wow32_test_errors);
    }
    {unsigned entering,owner,mode,cases=0,prior_errors=mvdm_host_wow32_test_errors;BOOL caught;ULONG result;
     for(entering=0;entering<2;++entering)for(owner=0;owner<3;++owner)
     for(mode=0;mode<4;++mode){
        mvdm_host_wow32_test_reset(0);mvdm_host_wow32_test_queue_mode=mode;mvdm_host_wow32_test_queue_calls=0;mvdm_host_wow32_test_queue_expected=owner!=2;
        fThunkDDEmsg=(BOOL)entering;caught=FALSE;result=0;
        __try{result=mvdm_host_wow32_test_queue_dispatch(owner);}
        __except(GetExceptionCode()==0xe0420952?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=TRUE;}
        MVDM_HOST_WOW32_TEST_CHECK(caught==(mode==1)&&result==((mode==1||mode==3)?0u:1234u));
        MVDM_HOST_WOW32_TEST_CHECK(fThunkDDEmsg==(BOOL)entering&&!mvdm_host_wow32_test_queue_depth&&mvdm_host_wow32_test_queue_calls==(mode==2?3u:1u));
        ++cases;
     }
     printf("QUEUE_SELECTOR cases=%u owners=3 modes=4 errors=%u full_queue_proof=0 guest_proof=0\n",
         cases,mvdm_host_wow32_test_errors-prior_errors);
    }
    {HOOKSTATEDATA hook={1};unsigned family,entry,cases=0,prior_errors=mvdm_host_wow32_test_errors;BOOL caught;LONG result;
     for(family=0;family<2;++family)for(entry=0;entry<2;++entry)for(mvdm_host_wow32_test_next_mode=0;mvdm_host_wow32_test_next_mode<4;++mvdm_host_wow32_test_next_mode){
        MSG16 input={1,WM_COPYDATA,2,0x01000000};
        wow_thunk_mode saved;
        mvdm_host_wow32_test_reset(mvdm_host_wow32_test_next_mode==2?3:0);mvdm_host_wow32_test_copy_fault=mvdm_host_wow32_test_next_mode==3;memcpy(mvdm_host_wow32_test_guest_stack,&input,sizeof(input));
        fThunkDDEmsg=entry;mvdm_host_wow32_test_next_calls=0;caught=FALSE;result=0;
        wow_original_thunk_capture(&saved);
        __try {
            __try {
                result=family?ThunkMsgFilterHook16(0,0,0x04000000,&hook):
                    ThunkCallWndProcHook16(0,0,0x04000000,&hook);
            } __finally {wow_original_thunk_restore(&saved);}
        } __except(GetExceptionCode()==0xe0420962||GetExceptionCode()==0xe0420950?
            EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=TRUE;}
        MVDM_HOST_WOW32_TEST_CHECK(result==(mvdm_host_wow32_test_next_mode==0?17:0)&&caught==(mvdm_host_wow32_test_next_mode==1||mvdm_host_wow32_test_next_mode==3)&&mvdm_host_wow32_test_next_calls==(mvdm_host_wow32_test_next_mode<2));
        MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_live&&!pCPDataFirst&&fThunkDDEmsg==(BOOL)entry);
        ++cases;
     }
     printf("REVERSE_SELECTOR cases=%u families=2 modes=4 errors=%u guest_proof=0\n",cases,mvdm_host_wow32_test_errors-prior_errors);
    }
    MVDM_HOST_WOW32_TEST_CHECK(!pCPDataFirst);VirtualFree(native,0,MEM_RELEASE);
    printf("COPYDATA_LIFETIME errors=%u scenarios=%u directions=2 stages=3 nested=1 immutable_release=1 exception=2 thread_status=1 hook_roles=2 filter_nested_different=1 embedded_headers=2 filter_output_rollback=1 guest_proof=0\n",mvdm_host_wow32_test_errors,mvdm_host_wow32_test_scenarios);
    return mvdm_host_wow32_test_errors?1:0;
}
