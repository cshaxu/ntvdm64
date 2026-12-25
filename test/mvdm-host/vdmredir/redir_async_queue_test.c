/* Exact original queue/interrupt bodies; real locks, controlled allocation
 * and ICA boundary. Does not execute a guest ISR or a network provider. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
typedef struct mvdm_host_vdmredir_test_disposition {struct mvdm_host_vdmredir_test_disposition *Next;VOID (*AsyncDispositionRoutine)(VOID);} VR_ASYNC_DISPOSITION;
static CRITICAL_SECTION AsyncEventQueueCritSec,QueuedInterruptCritSec;
static VR_ASYNC_DISPOSITION *AsyncEventQueueHead,*AsyncEventQueueTail;
static LONG QueuedInterrupts=-1;
static BOOLEAN FrozenVdmContext=FALSE;
static unsigned mvdm_host_vdmredir_test_checks,mvdm_host_vdmredir_test_failures,mvdm_host_vdmredir_test_alloc_fail,mvdm_host_vdmredir_test_live,mvdm_host_vdmredir_test_interrupts,mvdm_host_vdmredir_test_callbacks,mvdm_host_vdmredir_test_sequence;
static void mvdm_host_vdmredir_test_check(int ok,const char *label){++mvdm_host_vdmredir_test_checks;if(!ok){++mvdm_host_vdmredir_test_failures;printf("FAIL %s\n",label);}}
static HLOCAL mvdm_host_vdmredir_test_allocate(UINT flags,SIZE_T bytes){HLOCAL p;if(mvdm_host_vdmredir_test_alloc_fail)return NULL;p=LocalAlloc(flags,bytes);if(p)++mvdm_host_vdmredir_test_live;return p;}
static HLOCAL mvdm_host_vdmredir_test_release(HLOCAL p){if(p)--mvdm_host_vdmredir_test_live;return LocalFree(p);}
static void mvdm_host_vdmredir_test_interrupt(int ica,int line,int count){mvdm_host_vdmredir_test_check(ica==1&&line==3&&count==1,"REDIR.EXE INT 73h");++mvdm_host_vdmredir_test_interrupts;}
#define IF_DEBUG(x) if(0)
#define CRITDUMP(x) ((void)0)
#define DBGPRINT(...) ((void)0)
#define ICA_MASTER 0
#define ICA_SLAVE 1
#include "redir_interrupt.h"
#define LocalAlloc mvdm_host_vdmredir_test_allocate
#define LocalFree mvdm_host_vdmredir_test_release
#define call_ica_hw_interrupt mvdm_host_vdmredir_test_interrupt
#include "redir_queue_exact.h"
#undef LocalAlloc
#undef LocalFree
static void mvdm_host_vdmredir_test_first(void){mvdm_host_vdmredir_test_check(mvdm_host_vdmredir_test_sequence==0,"first callback order");mvdm_host_vdmredir_test_sequence=1;++mvdm_host_vdmredir_test_callbacks;}
static void mvdm_host_vdmredir_test_second(void){mvdm_host_vdmredir_test_check(mvdm_host_vdmredir_test_sequence==1,"second callback order");mvdm_host_vdmredir_test_sequence=2;++mvdm_host_vdmredir_test_callbacks;}
int main(void){
 InitializeCriticalSection(&AsyncEventQueueCritSec);InitializeCriticalSection(&QueuedInterruptCritSec);
 VrQueueCompletionHandler(mvdm_host_vdmredir_test_first);VrRaiseInterrupt();VrQueueCompletionHandler(mvdm_host_vdmredir_test_second);VrRaiseInterrupt();
 mvdm_host_vdmredir_test_check(mvdm_host_vdmredir_test_live==2&&mvdm_host_vdmredir_test_interrupts==1&&QueuedInterrupts==1,"two queued one delivered IRQ");
 VrHandleAsyncCompletion();VrDismissInterrupt();
 mvdm_host_vdmredir_test_check(mvdm_host_vdmredir_test_callbacks==1&&mvdm_host_vdmredir_test_live==1&&mvdm_host_vdmredir_test_interrupts==2&&QueuedInterrupts==0,"first completion delivers next IRQ");
 VrHandleAsyncCompletion();VrDismissInterrupt();
 mvdm_host_vdmredir_test_check(mvdm_host_vdmredir_test_callbacks==2&&mvdm_host_vdmredir_test_sequence==2&&!mvdm_host_vdmredir_test_live&&mvdm_host_vdmredir_test_interrupts==2&&QueuedInterrupts==-1&&!AsyncEventQueueHead,
       "last completion retires the queue without delivering a stray IRQ");
 mvdm_host_vdmredir_test_alloc_fail=1;VrQueueCompletionHandler(mvdm_host_vdmredir_test_first);
 mvdm_host_vdmredir_test_check(!mvdm_host_vdmredir_test_live&&!AsyncEventQueueHead&&mvdm_host_vdmredir_test_callbacks==2&&mvdm_host_vdmredir_test_interrupts==2&&QueuedInterrupts==-1,
       "failed allocation leaves the queue and interrupt state unchanged");
 mvdm_host_vdmredir_test_alloc_fail=0;mvdm_host_vdmredir_test_sequence=0;
 VrQueueCompletionHandler(mvdm_host_vdmredir_test_first);VrRaiseInterrupt();VrHandleAsyncCompletion();VrDismissInterrupt();
 mvdm_host_vdmredir_test_check(mvdm_host_vdmredir_test_callbacks==3&&mvdm_host_vdmredir_test_sequence==1&&!mvdm_host_vdmredir_test_live&&mvdm_host_vdmredir_test_interrupts==3&&QueuedInterrupts==-1&&!AsyncEventQueueHead,
       "queue can deliver again after draining and a failed allocation");
 DeleteCriticalSection(&AsyncEventQueueCritSec);DeleteCriticalSection(&QueuedInterruptCritSec);
 printf("REDIR_ASYNC_RESULT checks=%u failures=%u\n",mvdm_host_vdmredir_test_checks,mvdm_host_vdmredir_test_failures);
 return mvdm_host_vdmredir_test_failures?1:0;
}
