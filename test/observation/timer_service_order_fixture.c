/* Selected original service body; consumers record order, not device behavior. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
static int VDMForWOW;
static struct { int Focus; } sc;
static unsigned char WNTPifFgPr,WNTPifBgPr;
static char trace[32];
static unsigned count,wait_priority,wrong_thread;
static DWORD owner;
static void mark(char c) { if(GetCurrentThreadId()!=owner)++wrong_thread;trace[count++]=c;trace[count]=0; }
static void host_graphics_tick(void){mark('G');}
static void GetScaleEvent(void){mark('S');}
static void IDLE_tick(void){mark('I');}
static void PrioWaitIfIdle(unsigned char p){wait_priority=p;mark('W');}
static void quick_tick_recalibrate(void){mark('Q');}
static void host_com_heart_beat(void){mark('C');}
static void host_lpt_heart_beat(void){mark('L');}
static void host_flpy_heart_beat(void){mark('F');}
static void DemHeartBeat(void){mark('D');}
static void time_strobe(void){mark('T');}
static void PlayContinuousTone(void){mark('P');}
#include "timer_service_exact.h"
static int check(int wow,int focus,unsigned char fg,unsigned char bg,const char *expected,unsigned priority) {
    VDMForWOW=wow;sc.Focus=focus;WNTPifFgPr=fg;WNTPifBgPr=bg;
    count=0;trace[0]=0;wait_priority=999;host_timer_event();
    if(strcmp(trace,expected) || wait_priority!=priority || wrong_thread) {
        fprintf(stderr,"unexpected trace=%s priority=%u\n",trace,wait_priority);return 1;
    }
    printf("wow=%d focus=%d calls=%u trace=%s priority=%u\n",wow,focus,count,trace,wait_priority);return 0;
}
int main(void) {
    owner=GetCurrentThreadId();
    if(check(0,1,100,10,"GSIQCLFDTP",999) ||
       check(0,1,25,100,"GSIWQCLFDTP",25) ||
       check(0,0,100,40,"GSIWQCLFDTP",40) ||
       check(0,0,25,100,"GSIQCLFDTP",999) ||
       check(1,1,25,40,"QCLFDTP",999) ||
       check(1,0,25,40,"QCLFDTP",999))return 1;
    puts("TIMER_SERVICE_ORDER cases=6 original_body=1 same_thread=1");return 0;
}
