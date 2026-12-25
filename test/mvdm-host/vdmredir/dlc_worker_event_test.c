/* Exact initialization body; real event handles, controlled thread boundary.
 * This does not load DLCAPI or exercise a network adapter. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
static HANDLE DlcWorkerEvent,DlcWorkerCompletionEvent,DlcWorkerThreadHandle;
static unsigned mvdm_host_vdmredir_test_checks,mvdm_host_vdmredir_test_failures,mvdm_host_vdmredir_test_event_calls,mvdm_host_vdmredir_test_fail_event,mvdm_host_vdmredir_test_thread_calls,mvdm_host_vdmredir_test_closes;
static int mvdm_host_vdmredir_test_fail_thread;
static HANDLE mvdm_host_vdmredir_test_owned[3];
static void mvdm_host_vdmredir_test_check(int ok,const char *name){++mvdm_host_vdmredir_test_checks;if(!ok){++mvdm_host_vdmredir_test_failures;printf("FAIL %s\n",name);}}
static VOID VrDlcWorkerThread(LPVOID p){(void)p;}
static HANDLE mvdm_host_vdmredir_test_make_event(LPSECURITY_ATTRIBUTES a,BOOL manual,BOOL initial,LPCSTR name){
    HANDLE h;mvdm_host_vdmredir_test_check(!a&&!manual&&!initial&&!name,"original auto-reset event contract");
    if(++mvdm_host_vdmredir_test_event_calls==mvdm_host_vdmredir_test_fail_event){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    h=CreateEventA(a,manual,initial,name);mvdm_host_vdmredir_test_check(h!=NULL,"native event allocated");
    mvdm_host_vdmredir_test_owned[mvdm_host_vdmredir_test_event_calls-1]=h;return h;
}
static HANDLE mvdm_host_vdmredir_test_make_thread(LPSECURITY_ATTRIBUTES a,SIZE_T size,LPTHREAD_START_ROUTINE proc,LPVOID arg,DWORD flags,LPDWORD id){
    ++mvdm_host_vdmredir_test_thread_calls;mvdm_host_vdmredir_test_check(!a&&!size&&proc==(LPTHREAD_START_ROUTINE)VrDlcWorkerThread&&!arg&&!flags,"original worker launch contract");
    mvdm_host_vdmredir_test_check(DlcWorkerEvent!=NULL&&DlcWorkerCompletionEvent!=NULL,"both events precede thread");
    if(mvdm_host_vdmredir_test_fail_thread){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    *id=1;mvdm_host_vdmredir_test_owned[2]=CreateEventA(NULL,FALSE,FALSE,NULL);return mvdm_host_vdmredir_test_owned[2];
}
static BOOL mvdm_host_vdmredir_test_release_handle(HANDLE h){
    unsigned i;for(i=0;i<3;i++)if(h&&mvdm_host_vdmredir_test_owned[i]==h){mvdm_host_vdmredir_test_owned[i]=NULL;++mvdm_host_vdmredir_test_closes;return CloseHandle(h);}
    mvdm_host_vdmredir_test_check(0,"close only owned valid handles");return FALSE;
}
#undef CreateEvent
#define CreateEvent mvdm_host_vdmredir_test_make_event
#define CreateThread mvdm_host_vdmredir_test_make_thread
#define CloseHandle mvdm_host_vdmredir_test_release_handle
#include "dlc_worker_exact.h"
#undef CloseHandle
int main(void){
    static const struct {
        unsigned event_failure, thread_failure, success, threads, released;
    } cases[] = {
        {0,0,1,1,0},
        {1,0,0,0,0},
        {2,0,0,0,1},
        {0,1,0,1,2}
    };
    unsigned mode,i;BOOLEAN result;
    for(mode=0;mode<ARRAYSIZE(cases);mode++){
        mvdm_host_vdmredir_test_event_calls=mvdm_host_vdmredir_test_thread_calls=mvdm_host_vdmredir_test_closes=0;
        mvdm_host_vdmredir_test_fail_event=cases[mode].event_failure;
        mvdm_host_vdmredir_test_fail_thread=cases[mode].thread_failure;
        DlcWorkerEvent=DlcWorkerCompletionEvent=DlcWorkerThreadHandle=NULL;
        result=InitializeDlcWorkerThread();
        mvdm_host_vdmredir_test_check(result==cases[mode].success,"initialization result");
        mvdm_host_vdmredir_test_check(mvdm_host_vdmredir_test_thread_calls==cases[mode].threads,"no thread after event failure");
        mvdm_host_vdmredir_test_check(mvdm_host_vdmredir_test_closes==cases[mode].released,"failure event retirement count");
        if(cases[mode].success){
            mvdm_host_vdmredir_test_check(WaitForSingleObject(DlcWorkerEvent,0)==WAIT_TIMEOUT,"event initially unsignalled");
            mvdm_host_vdmredir_test_check(SetEvent(DlcWorkerCompletionEvent)&&WaitForSingleObject(DlcWorkerCompletionEvent,0)==WAIT_OBJECT_0&&WaitForSingleObject(DlcWorkerCompletionEvent,0)==WAIT_TIMEOUT,"completion auto-reset behavior");
        }else mvdm_host_vdmredir_test_check(!mvdm_host_vdmredir_test_owned[0]&&!mvdm_host_vdmredir_test_owned[1]&&!mvdm_host_vdmredir_test_owned[2],"no untransferred live handles");
        for(i=0;i<3;i++)if(mvdm_host_vdmredir_test_owned[i]){CloseHandle(mvdm_host_vdmredir_test_owned[i]);mvdm_host_vdmredir_test_owned[i]=NULL;}
    }
    printf("DLC_WORKER_EVENT checks=%u failures=%u\n",mvdm_host_vdmredir_test_checks,mvdm_host_vdmredir_test_failures);return mvdm_host_vdmredir_test_failures?1:0;
}
