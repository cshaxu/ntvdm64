/* Exact original queue/interrupt bodies; real locks, controlled allocation
 * and ICA boundary. Does not execute a guest ISR or a network provider. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
typedef struct disposition {struct disposition *Next;VOID (*AsyncDispositionRoutine)(VOID);} VR_ASYNC_DISPOSITION;
static CRITICAL_SECTION AsyncEventQueueCritSec,QueuedInterruptCritSec;
static VR_ASYNC_DISPOSITION *AsyncEventQueueHead,*AsyncEventQueueTail;
static LONG QueuedInterrupts=-1;
static BOOLEAN FrozenVdmContext=FALSE;
static unsigned checks,failures,alloc_fail,live,interrupts,callbacks,sequence;
static void check(int ok,const char *label){++checks;if(!ok){++failures;printf("FAIL %s\n",label);}}
static HLOCAL allocate(UINT flags,SIZE_T bytes){HLOCAL p;if(alloc_fail)return NULL;p=LocalAlloc(flags,bytes);if(p)++live;return p;}
static HLOCAL release(HLOCAL p){if(p)--live;return LocalFree(p);}
static void interrupt(int ica,int line,int count){check(ica==1&&line==3&&count==1,"REDIR.EXE INT 73h");++interrupts;}
#define IF_DEBUG(x) if(0)
#define CRITDUMP(x) ((void)0)
#define DBGPRINT(...) ((void)0)
#define ICA_MASTER 0
#define ICA_SLAVE 1
#include "redir_interrupt.h"
#define LocalAlloc allocate
#define LocalFree release
#define call_ica_hw_interrupt interrupt
#include "redir_queue_exact.h"
#undef LocalAlloc
#undef LocalFree
static void first(void){check(sequence==0,"first callback order");sequence=1;++callbacks;}
static void second(void){check(sequence==1,"second callback order");sequence=2;++callbacks;}
int main(void){
 InitializeCriticalSection(&AsyncEventQueueCritSec);InitializeCriticalSection(&QueuedInterruptCritSec);
 VrQueueCompletionHandler(first);VrRaiseInterrupt();VrQueueCompletionHandler(second);VrRaiseInterrupt();
 check(live==2&&interrupts==1&&QueuedInterrupts==1,"two queued one delivered IRQ");
 VrHandleAsyncCompletion();VrDismissInterrupt();
 check(callbacks==1&&live==1&&interrupts==2&&QueuedInterrupts==0,"first completion delivers next IRQ");
 VrHandleAsyncCompletion();VrDismissInterrupt();
 check(callbacks==2&&sequence==2&&!live&&interrupts==2&&QueuedInterrupts==-1&&!AsyncEventQueueHead,
       "last completion retires the queue without delivering a stray IRQ");
 alloc_fail=1;VrQueueCompletionHandler(first);
 check(!live&&!AsyncEventQueueHead&&callbacks==2&&interrupts==2&&QueuedInterrupts==-1,
       "failed allocation leaves the queue and interrupt state unchanged");
 alloc_fail=0;sequence=0;
 VrQueueCompletionHandler(first);VrRaiseInterrupt();VrHandleAsyncCompletion();VrDismissInterrupt();
 check(callbacks==3&&sequence==1&&!live&&interrupts==3&&QueuedInterrupts==-1&&!AsyncEventQueueHead,
       "queue can deliver again after draining and a failed allocation");
 DeleteCriticalSection(&AsyncEventQueueCritSec);DeleteCriticalSection(&QueuedInterruptCritSec);
 printf("REDIR_ASYNC_RESULT checks=%u failures=%u\n",checks,failures);
 return failures?1:0;
}
