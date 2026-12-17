/* Real NT PIT/PPI port handlers. The clock advances only between latches. */
#include <stdio.h>
typedef unsigned char byte;
typedef unsigned short port;
typedef unsigned long u32;
struct host_timeval { long tv_sec, tv_usec; };
static long now;
static int ppi;
static u32 period;
unsigned char *Start_of_M_area, *Gdp;
u32 dwWNTPifFlags;
void host_GetSysTime(struct host_timeval *time) { time->tv_sec=100; time->tv_usec=now; }
void host_timer_init(void) {}
void host_ica_lock(void) {}
void host_ica_unlock(void) {}
void ica_hw_interrupt_cancel(u32 adapter,u32 line) {}
void ica_hw_interrupt(u32 adapter,u32 line,long count) {}
int host_DelayHwInterrupt(int irq,int count,u32 delay) { return 1; }
int RegisterEOIHook(int irq,void (*hook)(int,int)) { return 1; }
void fla_outb(port address,byte value) {}
void io_define_inb(byte adapter,void (*fn)(port,byte *)) {}
void io_define_outb(byte adapter,void (*fn)(port,byte)) {}
int io_connect_port(port address,byte adapter,byte mode) { return 1; }
void host_timer2_waveform(unsigned int delay,u32 low,u32 high,int start,int repeat)
{
    period=repeat ? low+high : 0;
}
void HostPpiState(byte value) { ppi=value; }
extern void SWTMR_init_funcptrs(void),timer_init(void),timer_post(void),ppi_init(void);
extern void SWTMR_inb(port,byte *),SWTMR_outb(port,byte);
extern void ppi_inb(port,byte *),ppi_outb(port,byte);

static unsigned count(void)
{
    byte lo,hi;
    SWTMR_outb(0x43,0x80);
    SWTMR_inb(0x42,&lo);
    SWTMR_inb(0x42,&hi);
    return lo+256u*hi;
}

static int sample(byte bits)
{
    byte value;
    unsigned first,second;
    ppi_outb(0x61,bits);
    ppi_inb(0x61,&value);
    first=count();
    now+=115;
    second=count();
    printf("PPI %u read %u PIT2 %u -> %u period %lu\n",bits,value&3,first,second,period);
    return (value&3)!=bits || ppi!=bits || (first!=second)!=(bits&1) ||
           period!=((bits&1) ? 0x468u : 0);
}

int main(void)
{
    int failures;
    ppi_init();
    SWTMR_init_funcptrs();
    timer_init();
    timer_post();
    failures=sample(0);
    failures+=sample(3);
    ppi_init();
    SWTMR_init_funcptrs();
    timer_init();
    timer_post();
    failures+=sample(1);
    failures+=sample(0);
    printf("PIT2_GATE cases=4 failures=%d\n",failures);
    return failures;
}
