/* Input consumer, pause and resume tested with controlled queue and PIC inputs.
 * The real Win95 test separately proves early EOI and callback ordering. */
#include <stdio.h>
#include <stdlib.h>
#define VOID void
#define TRUE 1
#define FALSE 0
typedef unsigned short MOUSE_CALL_MASK;
typedef struct { short x,y; } MOUSE_VECTOR;
typedef struct { MOUSE_VECTOR position; unsigned short button_status; } MOUSE_CURSOR_STATUS;
static struct { unsigned button_l,button_r; } os_pointer_data;
static int bSuspendMouseInterrupts,bMseEoiPending,bPointerInSamePlace=1;
static unsigned MseIntLazyCount;
static int mvdm_host_host_test_locked,mvdm_host_host_test_queued,mvdm_host_host_test_route,mvdm_host_host_test_consumed,mvdm_host_host_test_assembled,mvdm_host_host_test_scheduled;
static void mvdm_host_host_test_check(int ok){if(!ok){puts("FAIL mouse consume lifecycle");exit(1);}}
static void host_ica_lock(void){mvdm_host_host_test_check(!mvdm_host_host_test_locked);mvdm_host_host_test_locked=1;}
static void host_ica_unlock(void){mvdm_host_host_test_check(mvdm_host_host_test_locked);mvdm_host_host_test_locked=0;}
static void mvdm_host_host_test_consume(void){mvdm_host_host_test_check(mvdm_host_host_test_locked && mvdm_host_host_test_queued);--mvdm_host_host_test_queued;++mvdm_host_host_test_consumed;os_pointer_data.button_l=0;}
static int mvdm_softpc_mouse_apply(MOUSE_CURSOR_STATUS*c,MOUSE_VECTOR*v){
 (void)c;(void)v;
 if(mvdm_host_host_test_route)mvdm_host_host_test_consume();return mvdm_host_host_test_route;
}
static void GetNextMouseEvent(void){mvdm_host_host_test_consume();}
static void ScaleToWindowedVirtualCoordinates(short*x,short*y,MOUSE_VECTOR*v){(void)x;(void)y;(void)v;}
static void AssembleCallMask(MOUSE_CALL_MASK*m){++mvdm_host_host_test_assembled;*m=4;}
static int MoreMouseEvents(void){return mvdm_host_host_test_queued!=0;}
static void host_DelayHwInterrupt(int line,int count,unsigned delay){mvdm_host_host_test_check(mvdm_host_host_test_locked&&line==9&&count==1&&delay==10000);++mvdm_host_host_test_scheduled;}
static void HostIdleNoActivity(void){}
#include "mouse-consume.inc"
void verify_mouse_consume(void){
 int r;
 for(r=0;r!=2;++r){
  MOUSE_CURSOR_STATUS cursor={{12,34},0};MOUSE_VECTOR delta={0,0};MOUSE_CALL_MASK mask=31;
  mvdm_host_host_test_route=r;mvdm_host_host_test_queued=1;mvdm_host_host_test_consumed=mvdm_host_host_test_assembled=mvdm_host_host_test_scheduled=0;MseIntLazyCount=0;bMseEoiPending=0;
  os_pointer_data.button_l=1;os_pointer_data.button_r=1;
  SuspendMouseInterrupts();
  /* IRQ already accepted before Suspend; repeated service must not consume. */
  host_os_mouse_pointer(&cursor,&mask,&delta);
  host_os_mouse_pointer(&cursor,&mask,&delta);
  mvdm_host_host_test_check(!mvdm_host_host_test_locked&&bSuspendMouseInterrupts&&mvdm_host_host_test_queued==1&&!mvdm_host_host_test_consumed&&!mvdm_host_host_test_assembled);
  mvdm_host_host_test_check(cursor.button_status==3&&mask==0&&cursor.position.x==12&&cursor.position.y==34&&!delta.x&&!delta.y);
  ResumeMouseInterrupts();
  mvdm_host_host_test_check(!mvdm_host_host_test_locked&&!bSuspendMouseInterrupts&&mvdm_host_host_test_scheduled==1&&bMseEoiPending&&mvdm_host_host_test_queued==1);
  host_os_mouse_pointer(&cursor,&mask,&delta);
  mvdm_host_host_test_check(!mvdm_host_host_test_queued&&mvdm_host_host_test_consumed==1&&mvdm_host_host_test_assembled==1&&mask==4&&cursor.button_status==2&&!mvdm_host_host_test_locked);
  /* Existing pending IRQ must not be scheduled a second time. */
  mvdm_host_host_test_queued=1;SuspendMouseInterrupts();ResumeMouseInterrupts();mvdm_host_host_test_check(mvdm_host_host_test_scheduled==1);
  mvdm_host_host_test_queued=0;bMseEoiPending=0;SuspendMouseInterrupts();ResumeMouseInterrupts();mvdm_host_host_test_check(mvdm_host_host_test_scheduled==1);
 }
 puts("PASS: suspended callbacks retain input; original resume schedules once; both input routes preserved");
}
