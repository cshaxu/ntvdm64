#define _WIN32_WINNT 0x0A00
#include "../support/thread_join_fixture.h"
#include "ntvwm-exe/execution.h"
#include "ntvwm-exe/console_state.h"
#include "ntvwm-exe/presentation.h"
#include "compat/console/publication_interface.h"
#include "worker-base/input_watch_interface.h"
#include "native-membership-owner.inc"
#include "native-guard-owner.inc"
static ntvwm_exe_console_guard ntvwm_exe_test_storage;
static unsigned ntvwm_exe_test_locks,ntvwm_exe_test_disposed;
static DWORD ntvwm_exe_test_ready_result,ntvwm_exe_test_start_error;
static void ntvwm_exe_test_reset(void)
{ reset_join();ntvwm_exe_test_locks=ntvwm_exe_test_disposed=0;ntvwm_exe_test_ready_result=WAIT_OBJECT_0;ntvwm_exe_test_start_error=0; }
static DWORD ntvwm_exe_test_ready_wait(DWORD n,const HANDLE *h,BOOL all,DWORD timeout)
{ (void)n;(void)h;(void)all;(void)timeout;SetLastError(ERROR_INVALID_HANDLE);return ntvwm_exe_test_ready_result; }
static void *ntvwm_exe_test_allocate_owner(HANDLE h,DWORD flags,SIZE_T bytes)
{ (void)h;(void)flags;(void)bytes;ZeroMemory(&ntvwm_exe_test_storage,sizeof(ntvwm_exe_test_storage));return &ntvwm_exe_test_storage; }
static HANDLE ntvwm_exe_test_create_event(void *a,BOOL m,BOOL s,LPCWSTR n)
{ (void)a;(void)m;(void)s;(void)n;return (HANDLE)1; }
static HANDLE ntvwm_exe_test_create_thread(void *a,SIZE_T n,LPTHREAD_START_ROUTINE f,void *p,DWORD flags,DWORD *id)
{ (void)a;(void)n;(void)f;(void)flags;(void)id;((ntvwm_exe_console_guard*)p)->start_error=ntvwm_exe_test_start_error;return (HANDLE)2; }
static DWORD WINAPI ntvwm_exe_carrier_guard_thread(void *p){(void)p;return 0;}
static void ntvwm_exe_test_lock_owner(CRITICAL_SECTION *p){(void)p;++ntvwm_exe_test_locks;}
static void ntvwm_exe_test_unlock_owner(CRITICAL_SECTION *p){(void)p;--ntvwm_exe_test_locks;}
static void ntvwm_exe_test_delete_lock(CRITICAL_SECTION *p){(void)p;}
DWORD ntvwm_exe_console_hide(HWND w){(void)w;return 0;}
void compat_console_ntvwm_trace_error(const char *p,DWORD n,DWORD e){(void)p;(void)n;(void)e;}
void common_base_srv_client_stop_broker_watch(void) {}
void worker_base_input_watch_destroy(worker_base_input_watch *p){(void)p;++ntvwm_exe_test_disposed;}
void ntvwm_exe_presentation_close(ntvwm_exe_presentation *p){(void)p;++ntvwm_exe_test_disposed;}
#define WaitForMultipleObjects ntvwm_exe_test_ready_wait
#define HeapAlloc ntvwm_exe_test_allocate_owner
#define CreateEventW ntvwm_exe_test_create_event
#define CreateThread ntvwm_exe_test_create_thread
#define EnterCriticalSection ntvwm_exe_test_lock_owner
#define LeaveCriticalSection ntvwm_exe_test_unlock_owner
#define DeleteCriticalSection ntvwm_exe_test_delete_lock
#include "native-guard-join.inc"
#include "native-execution-join.inc"
#include "native-execution-finish.inc"
#include "native-membership-join.inc"
int main(void)
{
    static ntvwm_exe_executions owner;
    static ntvwm_exe_native_membership membership;ntvwm_exe_console_guard *out=NULL;unsigned i;
    owner.stop=owner.idle=(HANDLE)1;
    for(i=0;i<2;++i){
        ntvwm_exe_test_reset();ntvwm_exe_test_storage.thread=(HANDLE)2;ntvwm_exe_test_storage.stop=ntvwm_exe_test_storage.ready=(HANDLE)1;
        signal_ok=i!=0;join_result=i==1 ? WAIT_FAILED : WAIT_OBJECT_0;
        if(!setjmp(fatal)){ntvwm_exe_console_guard_stop(&ntvwm_exe_test_storage);CHECK(0);}
        CHECK(!closed && !freed && signals==1 && waits==i);
        ntvwm_exe_test_reset();signal_ok=i!=0;join_result=i==1 ? WAIT_FAILED : WAIT_OBJECT_0;
        if(!setjmp(fatal)){ntvwm_exe_executions_close(&owner);CHECK(0);}
        CHECK(!closed && !freed && !ntvwm_exe_test_locks && signals==1 && waits==i);
    }
    membership.quit=membership.thread=(HANDLE)1;
    membership.lock=&owner.lock;
    for(i=0;i<2;++i){
        ntvwm_exe_test_reset();signal_ok=i!=0;join_result=i==1 ? WAIT_FAILED : WAIT_OBJECT_0;
        if(!setjmp(fatal)){ntvwm_exe_membership_close(&membership);CHECK(0);}
        CHECK(!closed && !ntvwm_exe_test_disposed && membership.thread && signals==1 && waits==i);
    }
    ntvwm_exe_test_reset();ntvwm_exe_membership_close(&membership);CHECK(ntvwm_exe_test_disposed==2 && closed==2 && !membership.thread && membership.lock==&owner.lock);
    ntvwm_exe_test_reset();ntvwm_exe_console_guard_stop(&ntvwm_exe_test_storage);CHECK(closed==3 && freed==1);
    ntvwm_exe_test_reset();ntvwm_exe_executions_close(&owner);CHECK(closed==2 && !freed && !ntvwm_exe_test_locks);
    ntvwm_exe_test_reset();ntvwm_exe_test_ready_result=WAIT_FAILED;
    CHECK(ntvwm_exe_console_guard_start((HWND)1,&out)==ERROR_INVALID_HANDLE && !out);
    CHECK(closed==3 && freed==1 && waits==1);
    ntvwm_exe_test_reset();ntvwm_exe_test_ready_result=WAIT_OBJECT_0+1;ntvwm_exe_test_start_error=ERROR_ACCESS_DENIED;
    CHECK(ntvwm_exe_console_guard_start((HWND)1,&out)==ERROR_ACCESS_DENIED && !out);
    CHECK(closed==3 && freed==1);
    ntvwm_exe_test_reset();ntvwm_exe_test_ready_result=WAIT_OBJECT_0+1;
    CHECK(ntvwm_exe_console_guard_start((HWND)1,&out)==ERROR_OPERATION_ABORTED && !out);
    ntvwm_exe_test_reset();CHECK(!ntvwm_exe_console_guard_start((HWND)1,&out) && out==&ntvwm_exe_test_storage && !freed);
    ntvwm_exe_console_guard_stop(out);CHECK(freed==1);
    ntvwm_exe_test_reset();owner.active=1;signal_ok=FALSE;
    if(!setjmp(fatal)){ntvwm_exe_finish_request(&owner);CHECK(0);}
    CHECK(!freed && !closed && owner.active==0);
    ntvwm_exe_test_reset();owner.active=1;ntvwm_exe_finish_request(&owner);CHECK(signals==1 && !ntvwm_exe_test_locks);
    puts("NATIVE-JOIN-PASS signal-failure wait-failure readiness thread-exit drain ownership membership");return 0;
}
