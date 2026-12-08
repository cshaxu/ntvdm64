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
static int old_x,old_y,bFunctionZeroReset,bFunctionFour;
static short newF4x,newF4y;
static int locked,queued,route,consumed,published,scheduled;
static void check(int ok){if(!ok){puts("FAIL mouse consume lifecycle");exit(1);}}
static void host_ica_lock(void){check(!locked);locked=1;}
static void host_ica_unlock(void){check(locked);locked=0;}
static void consume(void){check(locked && queued);--queued;++consumed;os_pointer_data.button_l=0;}
static int mvdm_softpc_mouse_apply(MOUSE_CURSOR_STATUS*c,MOUSE_VECTOR*v,int*x,int*y,int*u,int z,int*f,short*a,short*b){
 (void)c;(void)v;(void)x;(void)y;(void)u;(void)z;(void)f;(void)a;(void)b;
 if(route)consume();return route;
}
static void GetNextMouseEvent(void){consume();}
static void ScaleToWindowedVirtualCoordinates(short*x,short*y,MOUSE_VECTOR*v){(void)x;(void)y;(void)v;}
static int mvdm_softpc_wow_page_domain_publish_cursor(long x,long y){(void)x;(void)y;++published;return 0;}
static void AssembleCallMask(MOUSE_CALL_MASK*m){*m=4;}
static int MoreMouseEvents(void){return queued!=0;}
static void host_DelayHwInterrupt(int line,int count,unsigned delay){check(locked&&line==9&&count==1&&delay==10000);++scheduled;}
static void HostIdleNoActivity(void){}
#include "mouse-consume.inc"
void verify_mouse_consume(void){
 int r;
 for(r=0;r!=2;++r){
  MOUSE_CURSOR_STATUS cursor={{12,34},0};MOUSE_VECTOR delta={0,0};MOUSE_CALL_MASK mask=31;
  route=r;queued=1;consumed=published=scheduled=0;MseIntLazyCount=0;bMseEoiPending=0;
  os_pointer_data.button_l=1;os_pointer_data.button_r=1;
  SuspendMouseInterrupts();
  /* IRQ already accepted before Suspend; repeated service must not consume. */
  host_os_mouse_pointer(&cursor,&mask,&delta);
  host_os_mouse_pointer(&cursor,&mask,&delta);
  check(!locked&&bSuspendMouseInterrupts&&queued==1&&!consumed&&!published);
  check(cursor.button_status==3&&mask==0&&cursor.position.x==12&&cursor.position.y==34&&!delta.x&&!delta.y);
  ResumeMouseInterrupts();
  check(!locked&&!bSuspendMouseInterrupts&&scheduled==1&&bMseEoiPending&&queued==1);
  host_os_mouse_pointer(&cursor,&mask,&delta);
  check(!queued&&consumed==1&&published==1&&mask==4&&cursor.button_status==2&&!locked);
  /* Existing pending IRQ must not be scheduled a second time. */
  queued=1;SuspendMouseInterrupts();ResumeMouseInterrupts();check(scheduled==1);
  queued=0;bMseEoiPending=0;SuspendMouseInterrupts();ResumeMouseInterrupts();check(scheduled==1);
 }
 puts("PASS: suspended callbacks retain input; original resume schedules once; both input routes preserved");
}
