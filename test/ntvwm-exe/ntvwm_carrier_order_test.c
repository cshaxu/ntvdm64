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

static char calls[64];static unsigned used;
static DWORD checkpoint_error,paint_error,hide_error,bind_error,route;
static void record(char c){calls[used++]=c;calls[used]=0;}
DWORD common_base_srv_client_worker_io_checkpoint(DWORD reason,DWORD request,DWORD *decision)
{ (void)reason;(void)request;record('C');*decision=route;return checkpoint_error; }
DWORD worker_base_input_watch_bind(worker_base_input_watch *watch,HANDLE source)
{ (void)watch;(void)source;record('B');return bind_error; }
static compat_console_input_readiness readiness;
compat_console_input_readiness *worker_base_input_watch_readiness(worker_base_input_watch *watch)
{ (void)watch;record('A');return &readiness; }
DWORD ntvwm_presentation_input(ntvwm_presentation *p,HANDLE input,DWORD *accepted)
{ (void)p;(void)input;*accepted=1;record('I');return 0; }
DWORD ntvwm_presentation_end(ntvwm_presentation *p)
{ (void)p;record('E');return paint_error; }
DWORD ntvwm_presentation_flush(ntvwm_presentation *p)
{ (void)p;record('F');return paint_error; }
void ntvwm_presentation_close(ntvwm_presentation *p){(void)p;record('P');}
DWORD worker_base_channel_close(HANDLE *pipe,HANDLE *peer,HANDLE *ready)
{ (void)pipe;(void)peer;(void)ready;record('R');return 0; }
DWORD ntvwm_console_hide(HWND window){(void)window;record('H');return hide_error;}
void compat_console_ntvwm_trace_error(const char *stage,DWORD operation,DWORD error)
{ (void)stage;(void)operation;(void)error; }
void ntvwm_console_guard_stop(ntvwm_console_guard *guard){(void)guard;record('S');}
DWORD ntvwm_console_close(void){record('X');return 123;}

int main(void)
{
    native_membership state={0};CRITICAL_SECTION lock;unsigned i;
    struct {DWORD route,checkpoint,paint,hide,bind,result;const char *calls;} cases[]={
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
        used=0;calls[0]=0;route=cases[i].route;checkpoint_error=cases[i].checkpoint;
        paint_error=cases[i].paint;hide_error=cases[i].hide;bind_error=cases[i].bind;
        state.presenting=TRUE;state.users=1;state.presentation=(ntvwm_presentation *)(ULONG_PTR)1;
        result=end_io(&state,1);
        if(result!=cases[i].result || strcmp(calls,cases[i].calls) || state.users){
            printf("FAIL case=%u result=%lu calls=%s\n",i,result,calls);return 2;
        }
    }
    /* A queued input wake gets the lock before the presentation loop waits
     * on the broker's auto-reset release. Its sole release must remain pending. */
    state.io_release=CreateEventW(NULL,FALSE,TRUE,NULL);
    state.quit=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!state.io_release || !state.quit)return 4;
    used=0;bind_error=0;state.users=1;state.presenting=TRUE;
    state.presentation=(ntvwm_presentation *)(ULONG_PTR)1;
    InitializeCriticalSection(&readiness.lock);
    readiness.wake=CreateEventW(NULL,TRUE,TRUE,NULL);
    readiness.rearm=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(consume_input(&state) || WaitForSingleObject(state.io_release,0)!=WAIT_OBJECT_0 ||
        WaitForSingleObject(readiness.wake,0)!=WAIT_TIMEOUT ||
        WaitForSingleObject(readiness.rearm,0)!=WAIT_OBJECT_0 || strcmp(calls,"IA"))return 5;
    CloseHandle(readiness.wake);CloseHandle(readiness.rearm);DeleteCriticalSection(&readiness.lock);
    /* Once release commits, a stale input wake only unbinds. */
    if(membership_release_io(&state) || consume_input(&state) || strcmp(calls,"IAPRB"))return 6;
    CloseHandle(state.quit);CloseHandle(state.io_release);
    puts("PASS input wake preserves pending auto-reset release and ignores retired route");
    used=0;calls[0]=0;state.guard=(ntvwm_console_guard *)(ULONG_PTR)1;
    if(ntvwm_release_console_carrier(&state)!=123 || state.guard || strcmp(calls,"SX"))return 3;
    CloseHandle(state.admission_ready);DeleteCriticalSection(&lock);
    puts("PASS 8 final-I/O/hide/release/error cases; stop-before-close preserves result");return 0;
}
