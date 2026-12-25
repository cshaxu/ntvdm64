/* Real NT PIT/PPI port handlers. The clock advances only between latches. */
#include <stdio.h>
typedef unsigned char mvdm_host_system_test_byte;
typedef unsigned short mvdm_host_system_test_port;
typedef unsigned long mvdm_host_system_test_u32;
struct host_timeval { long tv_sec, tv_usec; };
static long mvdm_host_system_test_now;
static int mvdm_host_system_test_ppi;
static mvdm_host_system_test_u32 mvdm_host_system_test_period;
unsigned char *Start_of_M_area, *Gdp;
mvdm_host_system_test_u32 dwWNTPifFlags;
void host_GetSysTime(struct host_timeval *time) { time->tv_sec=100; time->tv_usec=mvdm_host_system_test_now; }
void host_timer_init(void) {}
void host_ica_lock(void) {}
void host_ica_unlock(void) {}
void ica_hw_interrupt_cancel(mvdm_host_system_test_u32 adapter,mvdm_host_system_test_u32 line) {}
void ica_hw_interrupt(mvdm_host_system_test_u32 adapter,mvdm_host_system_test_u32 line,long mvdm_host_system_test_count) {}
int host_DelayHwInterrupt(int irq,int mvdm_host_system_test_count,mvdm_host_system_test_u32 delay) { return 1; }
int RegisterEOIHook(int irq,void (*hook)(int,int)) { return 1; }
void fla_outb(mvdm_host_system_test_port address,mvdm_host_system_test_byte value) {}
void io_define_inb(mvdm_host_system_test_byte adapter,void (*fn)(mvdm_host_system_test_port,mvdm_host_system_test_byte *)) {}
void io_define_outb(mvdm_host_system_test_byte adapter,void (*fn)(mvdm_host_system_test_port,mvdm_host_system_test_byte)) {}
int io_connect_port(mvdm_host_system_test_port address,mvdm_host_system_test_byte adapter,mvdm_host_system_test_byte mode) { return 1; }
void host_timer2_waveform(unsigned int delay,mvdm_host_system_test_u32 low,mvdm_host_system_test_u32 high,int start,int repeat)
{
    mvdm_host_system_test_period=repeat ? low+high : 0;
}
void HostPpiState(mvdm_host_system_test_byte value) { mvdm_host_system_test_ppi=value; }
extern void SWTMR_init_funcptrs(void),timer_init(void),timer_post(void),ppi_init(void);
extern void SWTMR_inb(mvdm_host_system_test_port,mvdm_host_system_test_byte *),SWTMR_outb(mvdm_host_system_test_port,mvdm_host_system_test_byte);
extern void ppi_inb(mvdm_host_system_test_port,mvdm_host_system_test_byte *),ppi_outb(mvdm_host_system_test_port,mvdm_host_system_test_byte);

static unsigned mvdm_host_system_test_count(void)
{
    mvdm_host_system_test_byte lo,hi;
    SWTMR_outb(0x43,0x80);
    SWTMR_inb(0x42,&lo);
    SWTMR_inb(0x42,&hi);
    return lo+256u*hi;
}

static int mvdm_host_system_test_sample(mvdm_host_system_test_byte bits)
{
    mvdm_host_system_test_byte value;
    unsigned first,second;
    ppi_outb(0x61,bits);
    ppi_inb(0x61,&value);
    first=mvdm_host_system_test_count();
    mvdm_host_system_test_now+=115;
    second=mvdm_host_system_test_count();
    printf("PPI %u read %u PIT2 %u -> %u period %lu\n",bits,value&3,first,second,mvdm_host_system_test_period);
    return (value&3)!=bits || mvdm_host_system_test_ppi!=bits || (first!=second)!=(bits&1) ||
           mvdm_host_system_test_period!=((bits&1) ? 0x468u : 0);
}

int main(void)
{
    int failures;
    ppi_init();
    SWTMR_init_funcptrs();
    timer_init();
    timer_post();
    failures=mvdm_host_system_test_sample(0);
    failures+=mvdm_host_system_test_sample(3);
    ppi_init();
    SWTMR_init_funcptrs();
    timer_init();
    timer_post();
    failures+=mvdm_host_system_test_sample(1);
    failures+=mvdm_host_system_test_sample(0);
    printf("PIT2_GATE cases=4 failures=%d\n",failures);
    return failures;
}
