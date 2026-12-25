/* Exact production rundown/completion bodies and context layout, with a
 * controlled provider. Quarantine allocations expose early/double release. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsock2.h>
#include <stdio.h>
#include <stdlib.h>
typedef WORD HAND16;
typedef DWORD VPVOID;
#include "winsock_context_exact.h"
static LIST_ENTRY WWS32AsyncContextBlockListHead;
static CRITICAL_SECTION WWS32CriticalSection;
static struct {ULONG (*lpfn)();} wsockapis[2];
#define WOW_WSACANCELASYNCREQUEST 0
#define WOW_WSAGETLASTERROR 1
static unsigned mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures,mvdm_host_wow32_test_cancel_calls;
static int mvdm_host_wow32_test_error_code,mvdm_host_wow32_test_reentrant,mvdm_host_wow32_test_complete_other;
static struct {PWINSOCK_ASYNC_CONTEXT_BLOCK p;int active,buffreed,ctxfreed;} mvdm_host_wow32_test_owned[3];
static void mvdm_host_wow32_test_check(int ok,const char *s){++mvdm_host_wow32_test_checks;if(!ok){++mvdm_host_wow32_test_failures;printf("FAIL %s\n",s);}}
static void mvdm_host_wow32_test_tracked_free(void *p){int i;for(i=0;i<3;i++){
 if(p==mvdm_host_wow32_test_owned[i].p->Buffer32){mvdm_host_wow32_test_check(!mvdm_host_wow32_test_owned[i].active,"provider finished before buffer release");mvdm_host_wow32_test_check(!mvdm_host_wow32_test_owned[i].buffreed++,"buffer released once");return;}
 if(p==mvdm_host_wow32_test_owned[i].p){mvdm_host_wow32_test_check(!mvdm_host_wow32_test_owned[i].ctxfreed++,"context released once");return;}
 }mvdm_host_wow32_test_check(0,"known allocation");}
static void mvdm_host_wow32_test_list_init(PLIST_ENTRY h){h->Flink=h->Blink=h;}
static void mvdm_host_wow32_test_list_remove(PLIST_ENTRY e){e->Blink->Flink=e->Flink;e->Flink->Blink=e->Blink;}
static void mvdm_host_wow32_test_list_insert(PLIST_ENTRY h,PLIST_ENTRY e){e->Flink=h;e->Blink=h->Blink;h->Blink->Flink=e;h->Blink=e;}
#define InitializeListHead mvdm_host_wow32_test_list_init
#define RemoveEntryList mvdm_host_wow32_test_list_remove
#define InsertTailList mvdm_host_wow32_test_list_insert
#define RtlEnterCriticalSection EnterCriticalSection
#define RtlLeaveCriticalSection LeaveCriticalSection
#define free_w mvdm_host_wow32_test_tracked_free
#define WWS32_MESSAGE_ASYNC_SELECT 0
#define WWS32_MESSAGE_ASYNC_GETHOST 1
#define WWS32_MESSAGE_ASYNC_GETPROTO 2
#define WWS32_MESSAGE_ASYNC_GETSERV 3
#define ASSERT(x) mvdm_host_wow32_test_check(!!(x), #x)
static BOOL mvdm_host_wow32_test_conversion(HWND,UINT,WPARAM,LPARAM);
#define WWS32PostAsyncSelect mvdm_host_wow32_test_conversion
#define WWS32PostAsyncGetHost mvdm_host_wow32_test_conversion
#define WWS32PostAsyncGetProto mvdm_host_wow32_test_conversion
#define WWS32PostAsyncGetServ mvdm_host_wow32_test_conversion
static BOOL (*WWS32PostDispatchTable[])(HWND,UINT,WPARAM,LPARAM)={mvdm_host_wow32_test_conversion,mvdm_host_wow32_test_conversion,mvdm_host_wow32_test_conversion,mvdm_host_wow32_test_conversion};
typedef struct { WORD hAsyncTaskHandle; } WSACANCELASYNCREQUEST16, *PWSACANCELASYNCREQUEST16, *PVDMFRAME;
static DWORD WWS32ThreadSerialNumber;
static int mvdm_host_wow32_test_released;
#define WWS32IsThreadInitialized (WWS32ThreadSerialNumber != 0)
#define GETARGPTR(frame,size,arg) ((arg) = (frame))
#define FREEARGPTR(arg) (++mvdm_host_wow32_test_released)
#define GETWORD16(value) (value)
#define RETURN(value) return (value)
#ifndef FASTCALL
#define FASTCALL __fastcall
#endif
#include "winsock_rundown_exact.h"
static ULONG mvdm_host_wow32_test_request(DWORD serial, WORD alias) {
 WSACANCELASYNCREQUEST16 frame={alias};
 ULONG result;
 WWS32ThreadSerialNumber=serial;
 mvdm_host_wow32_test_released=0;
 result=WWS32WSACancelAsyncRequest(&frame);
 mvdm_host_wow32_test_check(mvdm_host_wow32_test_released==(serial!=0),"release mapped arguments exactly once");
 return result;
}
static HANDLE mvdm_host_wow32_test_converting,mvdm_host_wow32_test_release_conversion;
static BOOL mvdm_host_wow32_test_conversion(HWND window,UINT message,WPARAM value,LPARAM failure) {
 (void)window;(void)message;(void)value;
 if(failure)RaiseException(0xe0420001,0,0,NULL);
 SetEvent(mvdm_host_wow32_test_converting);
 if(WaitForSingleObject(mvdm_host_wow32_test_release_conversion,5000)!=WAIT_OBJECT_0) return FALSE;
 return TRUE;
}
static DWORD WINAPI mvdm_host_wow32_test_dispatch_thread(void *unused) {
 (void)unused;return WWS32DispatchPostMessage(NULL,1,0,0)?0:1;
}
static DWORD WINAPI mvdm_host_wow32_test_lock_thread(void *unused) {
 BOOL acquired=TryEnterCriticalSection(&WWS32CriticalSection);
 (void)unused;if(acquired)LeaveCriticalSection(&WWS32CriticalSection);
 return acquired?0:1;
}
static void mvdm_host_wow32_test_dispatch_contract(void) {
 HANDLE thread;DWORD code=1;BOOL acquired,caught=FALSE;
 mvdm_host_wow32_test_converting=CreateEvent(NULL,TRUE,FALSE,NULL);mvdm_host_wow32_test_release_conversion=CreateEvent(NULL,TRUE,FALSE,NULL);
 thread=CreateThread(NULL,0,mvdm_host_wow32_test_dispatch_thread,NULL,0,NULL);
 mvdm_host_wow32_test_check(thread&&WaitForSingleObject(mvdm_host_wow32_test_converting,5000)==WAIT_OBJECT_0,"completion entered converter");
 acquired=TryEnterCriticalSection(&WWS32CriticalSection);
 mvdm_host_wow32_test_check(!acquired,"completion retains retirement lock through buffer conversion");
 if(acquired)LeaveCriticalSection(&WWS32CriticalSection);
 SetEvent(mvdm_host_wow32_test_release_conversion);
 mvdm_host_wow32_test_check(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0,"completion returns without deadlock");
 GetExitCodeThread(thread,&code);mvdm_host_wow32_test_check(!code,"dispatcher preserves converter result");CloseHandle(thread);
 __try {WWS32DispatchPostMessage(NULL,1,0,1);}
 __except(GetExceptionCode()==0xe0420001?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=TRUE;}
 mvdm_host_wow32_test_check(caught,"converter exception propagates");
 thread=CreateThread(NULL,0,mvdm_host_wow32_test_lock_thread,NULL,0,NULL);
 mvdm_host_wow32_test_check(thread&&WaitForSingleObject(thread,5000)==WAIT_OBJECT_0,"exception unlock witness completes");
 GetExitCodeThread(thread,&code);mvdm_host_wow32_test_check(!code,"finally releases lock for another thread");CloseHandle(thread);
 CloseHandle(mvdm_host_wow32_test_converting);CloseHandle(mvdm_host_wow32_test_release_conversion);
}

static void mvdm_host_wow32_test_complete(int i){mvdm_host_wow32_test_owned[i].active=0;mvdm_host_wow32_test_check(WWS32FindAndRemoveAsyncContext(mvdm_host_wow32_test_owned[i].p->AsyncTaskHandle32)==NULL,"retired completion suppresses guest delivery");}
static ULONG mvdm_host_wow32_test_cancel(HANDLE h){int i;for(i=0;i<3&&mvdm_host_wow32_test_owned[i].p->AsyncTaskHandle32!=h;i++);mvdm_host_wow32_test_check(i<3,"known cancel handle");if(i==3)return -1;
 ++mvdm_host_wow32_test_cancel_calls;
 if(mvdm_host_wow32_test_reentrant){mvdm_host_wow32_test_complete(i);mvdm_host_wow32_test_check(!mvdm_host_wow32_test_owned[i].ctxfreed,"active cancel retains context across completion");}
 if(mvdm_host_wow32_test_complete_other&&i==0){mvdm_host_wow32_test_complete(1);mvdm_host_wow32_test_check(mvdm_host_wow32_test_owned[1].ctxfreed==1,"other retired request completes during cancel");}
 if(!mvdm_host_wow32_test_error_code||mvdm_host_wow32_test_error_code==WSAEALREADY||mvdm_host_wow32_test_error_code==WSAEINVAL)mvdm_host_wow32_test_owned[i].active=0;
 return mvdm_host_wow32_test_error_code?(ULONG)-1:0;
}
static ULONG mvdm_host_wow32_test_last_error(void){return mvdm_host_wow32_test_error_code;}
static void mvdm_host_wow32_test_setup(int error,int callback,int other){int i;
 mvdm_host_wow32_test_list_init(&WWS32AsyncContextBlockListHead);mvdm_host_wow32_test_cancel_calls=0;mvdm_host_wow32_test_error_code=error;mvdm_host_wow32_test_reentrant=callback;mvdm_host_wow32_test_complete_other=other;
 for(i=0;i<3;i++){mvdm_host_wow32_test_owned[i].p=calloc(1,sizeof(*mvdm_host_wow32_test_owned[i].p));mvdm_host_wow32_test_owned[i].p->Buffer32=calloc(1,256);mvdm_host_wow32_test_owned[i].p->ThreadSerialNumber=i==2?12:11;mvdm_host_wow32_test_owned[i].p->AsyncTaskHandle32=(HANDLE)(ULONG_PTR)(7+i);mvdm_host_wow32_test_owned[i].p->AsyncTaskHandle16=(HAND16)(i==1?102:101);mvdm_host_wow32_test_owned[i].active=1;mvdm_host_wow32_test_owned[i].buffreed=mvdm_host_wow32_test_owned[i].ctxfreed=0;mvdm_host_wow32_test_list_insert(&WWS32AsyncContextBlockListHead,&mvdm_host_wow32_test_owned[i].p->ContextBlockListEntry);}
}
static void mvdm_host_wow32_test_finish(void){int i;for(i=0;i<3;i++){free(mvdm_host_wow32_test_owned[i].p->Buffer32);free(mvdm_host_wow32_test_owned[i].p);}}
int main(void){int errors[]={0,WSAEALREADY,WSAEINVAL,WSAEINPROGRESS,WSAENETDOWN,WSANOTINITIALISED};int e,r,i;
 InitializeCriticalSection(&WWS32CriticalSection);wsockapis[0].lpfn=(ULONG(*)())mvdm_host_wow32_test_cancel;wsockapis[1].lpfn=mvdm_host_wow32_test_last_error;
 mvdm_host_wow32_test_setup(0,0,0);
 WWS32CancelAsyncRequestsForTask(12);
 mvdm_host_wow32_test_check(mvdm_host_wow32_test_cancel_calls==1&&mvdm_host_wow32_test_owned[2].ctxfreed==1,"tail request selected after unrelated entries");
 WWS32CancelAsyncRequestsForTask(11);
 mvdm_host_wow32_test_check(mvdm_host_wow32_test_cancel_calls==3&&WWS32AsyncContextBlockListHead.Flink==&WWS32AsyncContextBlockListHead,"last request unlinked");
 WWS32CancelAsyncRequestsForTask(11);
 mvdm_host_wow32_test_check(mvdm_host_wow32_test_cancel_calls==3,"empty list does not reuse last context");
 mvdm_host_wow32_test_finish();
 mvdm_host_wow32_test_setup(0,0,0);
 mvdm_host_wow32_test_check(mvdm_host_wow32_test_request(0,101)==SOCKET_ERROR&&GetLastError()==WSANOTINITIALISED,"uninitialized task rejected");
 mvdm_host_wow32_test_check(mvdm_host_wow32_test_request(99,101)==SOCKET_ERROR&&GetLastError()==WSAEINVAL,"unknown task rejected");
 mvdm_host_wow32_test_check(mvdm_host_wow32_test_request(11,999)==SOCKET_ERROR&&GetLastError()==WSAEINVAL&&!mvdm_host_wow32_test_cancel_calls,"unknown alias rejected before provider");
 mvdm_host_wow32_test_check(mvdm_host_wow32_test_request(12,101)==0&&mvdm_host_wow32_test_owned[2].ctxfreed==1&&!mvdm_host_wow32_test_owned[0].ctxfreed,"same alias selected by task");
 mvdm_host_wow32_test_check(mvdm_host_wow32_test_request(12,101)==SOCKET_ERROR&&mvdm_host_wow32_test_cancel_calls==1,"cancelled alias disappears");
 mvdm_host_wow32_test_check(mvdm_host_wow32_test_request(11,101)==0&&mvdm_host_wow32_test_owned[0].ctxfreed==1&&!mvdm_host_wow32_test_owned[1].ctxfreed,"sibling request survives");
 mvdm_host_wow32_test_complete(0);mvdm_host_wow32_test_check(mvdm_host_wow32_test_owned[0].buffreed==1&&mvdm_host_wow32_test_owned[0].ctxfreed==1,"late explicit completion does not release twice");
 mvdm_host_wow32_test_finish();
 mvdm_host_wow32_test_setup(WSAEINPROGRESS,0,0);
 mvdm_host_wow32_test_check(mvdm_host_wow32_test_request(11,102)==SOCKET_ERROR&&!mvdm_host_wow32_test_owned[1].ctxfreed&&!mvdm_host_wow32_test_owned[1].buffreed,"provider failure keeps both allocations");
 mvdm_host_wow32_test_error_code=0;
 mvdm_host_wow32_test_check(mvdm_host_wow32_test_request(11,102)==0&&mvdm_host_wow32_test_cancel_calls==2&&mvdm_host_wow32_test_owned[1].ctxfreed==1,"explicit retry uses original request");
 mvdm_host_wow32_test_finish();
 for(e=0;e<6;e++)for(r=0;r<2;r++){
  mvdm_host_wow32_test_setup(errors[e],r,0);WWS32CancelAsyncRequestsForTask(99);mvdm_host_wow32_test_check(!mvdm_host_wow32_test_cancel_calls,"unrelated task ignored");WWS32CancelAsyncRequestsForTask(11);
  mvdm_host_wow32_test_check(mvdm_host_wow32_test_cancel_calls==2,"both task requests cancelled once");mvdm_host_wow32_test_check(!mvdm_host_wow32_test_owned[2].buffreed&&!mvdm_host_wow32_test_owned[2].p->RundownState,"other task remains live");
  for(i=0;i<2;i++){
   if(e>=3&&!r){mvdm_host_wow32_test_check(!mvdm_host_wow32_test_owned[i].buffreed&&!mvdm_host_wow32_test_owned[i].ctxfreed,"unresolved provider buffer retained");((char*)mvdm_host_wow32_test_owned[i].p->Buffer32)[0]='x';}
   else mvdm_host_wow32_test_check(mvdm_host_wow32_test_owned[i].buffreed==1&&mvdm_host_wow32_test_owned[i].ctxfreed==1,"terminal request retired");
  }
  WWS32CancelAsyncRequestsForTask(11);mvdm_host_wow32_test_check(mvdm_host_wow32_test_cancel_calls==2,"rundown does not retry provider");
  for(i=0;i<2;i++){mvdm_host_wow32_test_complete(i);mvdm_host_wow32_test_check(mvdm_host_wow32_test_owned[i].buffreed==1&&mvdm_host_wow32_test_owned[i].ctxfreed==1,"late completion retires exactly once");mvdm_host_wow32_test_complete(i);}
  mvdm_host_wow32_test_owned[2].active=0;mvdm_host_wow32_test_check(WWS32FindAndRemoveAsyncContext((HANDLE)9)==mvdm_host_wow32_test_owned[2].p,"ordinary completion returns live context");mvdm_host_wow32_test_tracked_free(mvdm_host_wow32_test_owned[2].p->Buffer32);mvdm_host_wow32_test_tracked_free(mvdm_host_wow32_test_owned[2].p);mvdm_host_wow32_test_finish();
 }
 mvdm_host_wow32_test_setup(WSAEINPROGRESS,0,1);WWS32CancelAsyncRequestsForTask(11);mvdm_host_wow32_test_check(mvdm_host_wow32_test_cancel_calls==1,"completed sibling not cancelled again");mvdm_host_wow32_test_complete(0);mvdm_host_wow32_test_finish();
 mvdm_host_wow32_test_dispatch_contract();
 DeleteCriticalSection(&WWS32CriticalSection);printf("WOW_WINSOCK_RUNDOWN checks=%u failures=%u\n",mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures);return mvdm_host_wow32_test_failures?1:0;
}
