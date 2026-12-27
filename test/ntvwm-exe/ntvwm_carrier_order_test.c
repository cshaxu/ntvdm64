/* Test the actual main.c call ordering with finite typed boundary substitutes. */
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "common/protocol/frontend_protocol_interface.h"
#include "ntvwm-exe/console_state.h"
#include "ntvwm-exe/presentation.h"
#include "worker-base/channel_interface.h"
#include "worker-base/input_watch_interface.h"
#include "ntvwm-exe/execution.h"
#include "native-membership-owner.inc"
#include "native-release-io.inc"
#include "native-end-io.inc"
#include "native-consume-input.inc"
#include "native-release-carrier.inc"

static char ntvwm_exe_test_calls[64];static unsigned ntvwm_exe_test_used;
static DWORD ntvwm_exe_test_checkpoint_error,ntvwm_exe_test_paint_error,ntvwm_exe_test_hide_error,ntvwm_exe_test_bind_error,ntvwm_exe_test_route;
static void ntvwm_exe_test_record(char c){ntvwm_exe_test_calls[ntvwm_exe_test_used++]=c;ntvwm_exe_test_calls[ntvwm_exe_test_used]=0;}
DWORD common_base_srv_client_worker_io_checkpoint(DWORD reason,DWORD request,DWORD *decision)
{ (void)reason;(void)request;ntvwm_exe_test_record('C');*decision=ntvwm_exe_test_route;return ntvwm_exe_test_checkpoint_error; }
DWORD worker_base_input_watch_bind(worker_base_input_watch *watch,HANDLE source)
{ (void)watch;(void)source;ntvwm_exe_test_record('B');return ntvwm_exe_test_bind_error; }
static compat_console_input_readiness ntvwm_exe_test_readiness;
compat_console_input_readiness *worker_base_input_watch_readiness(worker_base_input_watch *watch)
{ (void)watch;ntvwm_exe_test_record('A');return &ntvwm_exe_test_readiness; }
DWORD ntvwm_exe_presentation_input(ntvwm_exe_presentation *p,HANDLE input,DWORD *accepted)
{ (void)p;(void)input;*accepted=1;ntvwm_exe_test_record('I');return 0; }
DWORD ntvwm_exe_presentation_end(ntvwm_exe_presentation *p)
{ (void)p;ntvwm_exe_test_record('E');return ntvwm_exe_test_paint_error; }
DWORD ntvwm_exe_presentation_flush(ntvwm_exe_presentation *p)
{ (void)p;ntvwm_exe_test_record('F');return ntvwm_exe_test_paint_error; }
void ntvwm_exe_presentation_close(ntvwm_exe_presentation *p){(void)p;ntvwm_exe_test_record('P');}
DWORD worker_base_channel_close(HANDLE *pipe,HANDLE *peer,HANDLE *ready)
{ (void)pipe;(void)peer;(void)ready;ntvwm_exe_test_record('R');return 0; }
DWORD ntvwm_exe_console_hide(HWND window){(void)window;ntvwm_exe_test_record('H');return ntvwm_exe_test_hide_error;}
void compat_console_ntvwm_trace_error(const char *stage,DWORD operation,DWORD error)
{ (void)stage;(void)operation;(void)error; }
void ntvwm_exe_console_guard_stop(ntvwm_exe_console_guard *guard){(void)guard;ntvwm_exe_test_record('S');}
DWORD ntvwm_exe_console_close(void){ntvwm_exe_test_record('X');return 123;}

int main(void)
{
    ntvwm_exe_native_membership state={0};CRITICAL_SECTION lock;unsigned i;
    struct {DWORD ntvwm_exe_test_route,checkpoint,paint,hide,bind,result;const char *ntvwm_exe_test_calls;} cases[]={
        {COMMON_PROTOCOL_WORKER_IO_KEEP,0,0,0,0,0,"CFH"},
        {COMMON_PROTOCOL_WORKER_IO_KEEP,0,0,5,0,0,"CFH"},
        {COMMON_PROTOCOL_WORKER_IO_KEEP,0,23,5,0,23,"CFH"},
        {COMMON_PROTOCOL_WORKER_IO_RELEASE,0,0,0,0,0,"CBEHPR"},
        {COMMON_PROTOCOL_WORKER_IO_RELEASE,0,0,5,0,0,"CBEHPR"},
        {COMMON_PROTOCOL_WORKER_IO_RELEASE,0,23,5,0,23,"CBEH"},
        {COMMON_PROTOCOL_WORKER_IO_RELEASE,0,0,5,6,6,"CBH"},
        {COMMON_PROTOCOL_WORKER_IO_KEEP,1722,0,5,0,1722,"CH"}
    };
    InitializeCriticalSection(&lock);state.lock=&lock;
    state.admission_ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!state.admission_ready)return 1;
    for(i=0;i<ARRAYSIZE(cases);++i) {
        DWORD result;
        ntvwm_exe_test_used=0;ntvwm_exe_test_calls[0]=0;ntvwm_exe_test_route=cases[i].ntvwm_exe_test_route;ntvwm_exe_test_checkpoint_error=cases[i].checkpoint;
        ntvwm_exe_test_paint_error=cases[i].paint;ntvwm_exe_test_hide_error=cases[i].hide;ntvwm_exe_test_bind_error=cases[i].bind;
        state.presenting=TRUE;state.users=1;state.presentation=(ntvwm_exe_presentation *)(ULONG_PTR)1;
        result=ntvwm_exe_end_io(&state,1,FALSE);
        if(result!=cases[i].result || strcmp(ntvwm_exe_test_calls,cases[i].ntvwm_exe_test_calls) || state.users){
            printf("FAIL case=%u result=%lu calls=%s\n",i,result,ntvwm_exe_test_calls);return 2;
        }
    }
    /* A queued input wake gets the lock before the presentation loop waits
     * on the broker's auto-reset release. Its sole release must remain pending. */
    state.io_release=CreateEventW(NULL,FALSE,TRUE,NULL);
    state.quit=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!state.io_release || !state.quit)return 4;
    ntvwm_exe_test_used=0;ntvwm_exe_test_bind_error=0;state.users=1;state.presenting=TRUE;
    state.presentation=(ntvwm_exe_presentation *)(ULONG_PTR)1;
    InitializeCriticalSection(&ntvwm_exe_test_readiness.lock);
    ntvwm_exe_test_readiness.wake=CreateEventW(NULL,TRUE,TRUE,NULL);
    ntvwm_exe_test_readiness.rearm=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(ntvwm_exe_consume_input(&state) || WaitForSingleObject(state.io_release,0)!=WAIT_OBJECT_0 ||
        WaitForSingleObject(ntvwm_exe_test_readiness.wake,0)!=WAIT_TIMEOUT ||
        WaitForSingleObject(ntvwm_exe_test_readiness.rearm,0)!=WAIT_OBJECT_0 || strcmp(ntvwm_exe_test_calls,"IA"))return 5;
    CloseHandle(ntvwm_exe_test_readiness.wake);CloseHandle(ntvwm_exe_test_readiness.rearm);DeleteCriticalSection(&ntvwm_exe_test_readiness.lock);
    /* Once release commits, a stale input wake only unbinds. */
    if(ntvwm_exe_membership_release_io(&state) || ntvwm_exe_consume_input(&state) || strcmp(ntvwm_exe_test_calls,"IAPRB"))return 6;
    CloseHandle(state.quit);CloseHandle(state.io_release);
    puts("PASS input wake preserves pending auto-reset release and ignores retired route");
    ntvwm_exe_test_used=0;ntvwm_exe_test_calls[0]=0;state.guard=(ntvwm_exe_console_guard *)(ULONG_PTR)1;
    if(ntvwm_exe_release_console_carrier(&state)!=123 || state.guard || strcmp(ntvwm_exe_test_calls,"SX"))return 3;
    CloseHandle(state.admission_ready);DeleteCriticalSection(&lock);
    puts("PASS 8 final-I/O/hide/release/error cases; stop-before-close preserves result");return 0;
}
