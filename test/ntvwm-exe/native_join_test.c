#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <stdio.h>
#include <setjmp.h>
#include "ntvwm-exe/execution.h"
#include "ntvwm-exe/console_state.h"
#include "ntvwm-exe/presentation.h"
#include "compat/include/publication.h"
#include "worker-base/input_watch.h"
#include "native-input-watch-owner.inc"
#include "native-publication-owner.inc"
#include "native-membership-owner.inc"
#include "native-guard-owner.inc"
#include "native-execution-owner.inc"
static jmp_buf fatal;
static ntvwm_console_guard storage;
static unsigned freed,closed,signals,waits,locks,disposed;
static BOOL signal_ok;
static DWORD join_result,ready_result,start_error;
static void reset(void)
{ freed=closed=signals=waits=locks=disposed=0;signal_ok=TRUE;join_result=ready_result=WAIT_OBJECT_0;start_error=0; }
static BOOL signal_event(HANDLE h){(void)h;++signals;SetLastError(ERROR_INVALID_HANDLE);return signal_ok;}
static DWORD join_thread(HANDLE h,DWORD timeout){(void)h;(void)timeout;++waits;SetLastError(ERROR_INVALID_HANDLE);return join_result;}
static DWORD ready_wait(DWORD n,const HANDLE *h,BOOL all,DWORD timeout)
{ (void)n;(void)h;(void)all;(void)timeout;SetLastError(ERROR_INVALID_HANDLE);return ready_result; }
static BOOL close_handle(HANDLE h){(void)h;++closed;return TRUE;}
static BOOL free_owner(HANDLE h,DWORD flags,void *p){(void)h;(void)flags;(void)p;++freed;return TRUE;}
static void *allocate_owner(HANDLE h,DWORD flags,SIZE_T bytes)
{ (void)h;(void)flags;(void)bytes;ZeroMemory(&storage,sizeof(storage));return &storage; }
static HANDLE create_event(void *a,BOOL m,BOOL s,LPCWSTR n)
{ (void)a;(void)m;(void)s;(void)n;return (HANDLE)1; }
static HANDLE create_thread(void *a,SIZE_T n,LPTHREAD_START_ROUTINE f,void *p,DWORD flags,DWORD *id)
{ (void)a;(void)n;(void)f;(void)flags;(void)id;((ntvwm_console_guard*)p)->start_error=start_error;return (HANDLE)2; }
static DWORD WINAPI carrier_guard_thread(void *p){(void)p;return 0;}
static void lock_owner(CRITICAL_SECTION *p){(void)p;++locks;}
static void unlock_owner(CRITICAL_SECTION *p){(void)p;--locks;}
static void delete_lock(CRITICAL_SECTION *p){(void)p;}
DWORD ntvwm_console_hide(HWND w){(void)w;return 0;}
void ntvwm_trace_error(const char *p,DWORD n,DWORD e){(void)p;(void)n;(void)e;}
static void worker_base_unwatch_service(void) {}
void worker_base_input_watch_destroy(worker_base_input_watch *p){(void)p;++disposed;}
void ntvwm_presentation_close(ntvwm_presentation *p){(void)p;++disposed;}
#define SetEvent signal_event
#define WaitForSingleObject join_thread
#define WaitForMultipleObjects ready_wait
#define CloseHandle close_handle
#define HeapFree free_owner
#define HeapAlloc allocate_owner
#define CreateEventW create_event
#define CreateThread create_thread
#define EnterCriticalSection lock_owner
#define LeaveCriticalSection unlock_owner
#define DeleteCriticalSection delete_lock
#define RaiseFailFastException(a,b,c) longjmp(fatal,1)
#include "native-guard-join.inc"
#include "native-execution-join.inc"
#include "native-execution-finish.inc"
#include "native-publication-free.inc"
#include "native-publication-join.inc"
#include "native-membership-join.inc"
#define worker_base_input_watch_destroy fixture_watch_destroy
#include "native-input-watch-join.inc"
#undef worker_base_input_watch_destroy
#define CHECK(x) do{if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void)
{
    static ntvwm_executions owner;static worker_base_publication publisher;
    static worker_base_input_watch watch;
    static native_membership membership;ntvwm_console_guard *out=NULL;unsigned i;
    owner.stop=owner.idle=owner.broker_failed=(HANDLE)1;
    for(i=0;i<2;++i){
        reset();storage.thread=(HANDLE)2;storage.stop=storage.ready=(HANDLE)1;
        signal_ok=i!=0;join_result=i==1 ? WAIT_FAILED : WAIT_OBJECT_0;
        if(!setjmp(fatal)){ntvwm_console_guard_stop(&storage);CHECK(0);}
        CHECK(!closed && !freed && signals==1 && waits==i);
        reset();signal_ok=i!=0;join_result=i==1 ? WAIT_FAILED : WAIT_OBJECT_0;
        if(!setjmp(fatal)){ntvwm_executions_close(&owner);CHECK(0);}
        CHECK(!closed && !freed && !locks && signals==1 && waits==i);
    }
    watch.local_stop=watch.thread=watch.source=watch.readiness.wake=watch.readiness.rearm=(HANDLE)1;
    for(i=0;i<2;++i) {
        reset();signal_ok=i!=0;join_result=i==1 ? WAIT_FAILED : WAIT_OBJECT_0;
        if(!setjmp(fatal)){fixture_watch_destroy(&watch);CHECK(0);}
        CHECK(!closed && !freed && signals==1 && waits==i);
    }
    reset();fixture_watch_destroy(&watch);CHECK(freed==1 && closed==5);
    ZeroMemory(&watch,sizeof(watch));
    reset();fixture_watch_destroy(&watch);CHECK(freed==1 && !closed && !waits);
    publisher.stop=publisher.thread=(HANDLE)1;
    publisher.pending.payload=(BYTE*)1;membership.quit=membership.thread=(HANDLE)1;
    membership.lock=&owner.lock;
    for(i=0;i<2;++i){
        reset();signal_ok=i!=0;join_result=i==1 ? WAIT_FAILED : WAIT_OBJECT_0;
        if(!setjmp(fatal)){worker_base_publication_destroy(&publisher);CHECK(0);}
        CHECK(!closed && !freed && publisher.pending.payload && signals==1 && waits==i);
        reset();signal_ok=i!=0;join_result=i==1 ? WAIT_FAILED : WAIT_OBJECT_0;
        if(!setjmp(fatal)){membership_close(&membership);CHECK(0);}
        CHECK(!closed && !disposed && membership.thread && signals==1 && waits==i);
    }
    reset();worker_base_publication_destroy(&publisher);CHECK(freed==2 && closed==2 && !publisher.pending.payload);
    reset();membership_close(&membership);CHECK(disposed==2 && closed==2 && !membership.thread && membership.lock==&owner.lock);
    reset();ntvwm_console_guard_stop(&storage);CHECK(closed==3 && freed==1);
    reset();ntvwm_executions_close(&owner);CHECK(closed==3 && freed==1 && !locks);
    reset();ready_result=WAIT_FAILED;
    CHECK(ntvwm_console_guard_start((HWND)1,&out)==ERROR_INVALID_HANDLE && !out);
    CHECK(closed==3 && freed==1 && waits==1);
    reset();ready_result=WAIT_OBJECT_0+1;start_error=ERROR_ACCESS_DENIED;
    CHECK(ntvwm_console_guard_start((HWND)1,&out)==ERROR_ACCESS_DENIED && !out);
    CHECK(closed==3 && freed==1);
    reset();ready_result=WAIT_OBJECT_0+1;
    CHECK(ntvwm_console_guard_start((HWND)1,&out)==ERROR_OPERATION_ABORTED && !out);
    reset();CHECK(!ntvwm_console_guard_start((HWND)1,&out) && out==&storage && !freed);
    ntvwm_console_guard_stop(out);CHECK(freed==1);
    reset();owner.active=1;signal_ok=FALSE;
    if(!setjmp(fatal)){finish_request(&owner);CHECK(0);}
    CHECK(!freed && !closed && owner.active==0);
    reset();owner.active=1;finish_request(&owner);CHECK(signals==1 && !locks);
    puts("NATIVE-JOIN-PASS signal-failure wait-failure readiness thread-exit drain ownership publisher membership input-watch");return 0;
}