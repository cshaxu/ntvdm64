/* Service consumers record call order and the calling thread. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
static int VDMForWOW;
static struct { int Focus; } sc;
static unsigned char WNTPifFgPr,WNTPifBgPr;
static char mvdm_host_host_test_trace[32];
static unsigned mvdm_host_host_test_count,mvdm_host_host_test_wait_priority,mvdm_host_host_test_wrong_thread;
static DWORD mvdm_host_host_test_owner;
static void mvdm_host_host_test_mark(char c) { if(GetCurrentThreadId()!=mvdm_host_host_test_owner)++mvdm_host_host_test_wrong_thread;mvdm_host_host_test_trace[mvdm_host_host_test_count++]=c;mvdm_host_host_test_trace[mvdm_host_host_test_count]=0; }
static void host_graphics_tick(void){mvdm_host_host_test_mark('G');}
static void GetScaleEvent(void){mvdm_host_host_test_mark('S');}
static void IDLE_tick(void){mvdm_host_host_test_mark('I');}
static void PrioWaitIfIdle(unsigned char p){mvdm_host_host_test_wait_priority=p;mvdm_host_host_test_mark('W');}
static void quick_tick_recalibrate(void){mvdm_host_host_test_mark('Q');}
static void host_com_heart_beat(void){mvdm_host_host_test_mark('C');}
static void host_lpt_heart_beat(void){mvdm_host_host_test_mark('L');}
static void host_flpy_heart_beat(void){mvdm_host_host_test_mark('F');}
static void DemHeartBeat(void){mvdm_host_host_test_mark('D');}
static void time_strobe(void){mvdm_host_host_test_mark('T');}
static void PlayContinuousTone(void){mvdm_host_host_test_mark('P');}
#include "timer_service_exact.h"
static int mvdm_host_host_test_check(int wow,int focus,unsigned char fg,unsigned char bg,const char *expected,unsigned priority) {
    VDMForWOW=wow;sc.Focus=focus;WNTPifFgPr=fg;WNTPifBgPr=bg;
    mvdm_host_host_test_count=0;mvdm_host_host_test_trace[0]=0;mvdm_host_host_test_wait_priority=999;host_timer_event();
    if(strcmp(mvdm_host_host_test_trace,expected) || mvdm_host_host_test_wait_priority!=priority || mvdm_host_host_test_wrong_thread) {
        fprintf(stderr,"unexpected trace=%s priority=%u\n",mvdm_host_host_test_trace,mvdm_host_host_test_wait_priority);return 1;
    }
    printf("wow=%d focus=%d calls=%u trace=%s priority=%u\n",wow,focus,mvdm_host_host_test_count,mvdm_host_host_test_trace,mvdm_host_host_test_wait_priority);return 0;
}
int main(void) {
    mvdm_host_host_test_owner=GetCurrentThreadId();
    if(mvdm_host_host_test_check(0,1,100,10,"GSIQCLFDTP",999) ||
       mvdm_host_host_test_check(0,1,25,100,"GSIWQCLFDTP",25) ||
       mvdm_host_host_test_check(0,0,100,40,"GSIWQCLFDTP",40) ||
       mvdm_host_host_test_check(0,0,25,100,"GSIQCLFDTP",999) ||
       mvdm_host_host_test_check(1,1,25,40,"QCLFDTP",999) ||
       mvdm_host_host_test_check(1,0,25,40,"QCLFDTP",999))return 1;
    puts("TIMER_SERVICE_ORDER cases=6 original_body=1 same_thread=1");return 0;
}
