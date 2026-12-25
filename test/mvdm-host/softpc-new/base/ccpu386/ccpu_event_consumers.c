#include <windows.h>
#include <stdio.h>
#include <assert.h>
typedef unsigned int IUH;
typedef unsigned long IUM32;
typedef int IBOOL;
typedef unsigned long IU32;
typedef unsigned short IU16;
typedef long IS32;
#define LOCAL static
#define GLOBAL
#define IPT1(t,n) (t n)
#define VOID void
#define IFN0() (void)
#define IFN1(t,n) (t n)
#define IFN2(t,n,u,m) (t n, u m)

static unsigned mvdm_host_ccpu386_test_resets, mvdm_host_ccpu386_test_ticks, mvdm_host_ccpu386_test_sad, mvdm_host_ccpu386_test_steps, mvdm_host_ccpu386_test_io_calls;
static int mvdm_host_ccpu386_test_io_reassert;
static int mvdm_host_ccpu386_test_interrupt_enabled;
#include "notification_body.inc"
static void c_cpu_reset(void) { ++mvdm_host_ccpu386_test_resets; }
static void host_timer_event(void) { ++mvdm_host_ccpu386_test_ticks; }
static void host_sigio_event(void) { ++mvdm_host_ccpu386_test_io_calls; if (mvdm_host_ccpu386_test_io_reassert) { mvdm_host_ccpu386_test_io_reassert=0; c_cpu_raise_event(CPU_SIGIO_EXCEPTION_MASK); } }
static void force_yoda(void) { ++mvdm_host_ccpu386_test_sad; }
#define GET_IF() mvdm_host_ccpu386_test_interrupt_enabled
#define SYNCH_TICK() do { ++mvdm_host_ccpu386_test_steps; if (cpu_heartbeat <= 1) c_cpu_raise_event(CPU_RESET_EXCEPTION_MASK); assert(mvdm_host_ccpu386_test_steps < 4); } while (0)
static BOOL quick_mode;
static IU32 cpu_heartbeat;
static unsigned mvdm_host_ccpu386_test_quick_dispatches;
static void dispatch_q_event(void) { ++mvdm_host_ccpu386_test_quick_dispatches; }
#include "event-calibration.inc"
#include "event-quick-tick.inc"
static unsigned c_cpu_q_ev_get_count(void) { return cpu_heartbeat; }
static void mvdm_softpc_ccpu_wait_for_event(void) { assert(0); }
static void mvdm_host_ccpu386_test_halt_consumer(void) {
#include "event-halt.inc"
 }
#define INTERNAL 0
#define SET_POP_DISP(x) ((void)(x))
static void mvdm_host_ccpu386_test_reset_consumer(void) {
  int doing_contributory, doing_page_fault, doing_double_fault, doing_fault, EXT;

#include "event-reset.inc"

NEXT_INST: ;
}
static void mvdm_host_ccpu386_test_timer_consumer(void) {
#include "event-timer.inc"
 }
static unsigned mvdm_host_ccpu386_test_deliveries, mvdm_host_ccpu386_test_acknowledges, mvdm_host_ccpu386_test_hook_calls;
static int mvdm_host_ccpu386_test_hook_handled;
static int mvdm_host_ccpu386_test_ack_result, mvdm_host_ccpu386_test_reassert, mvdm_host_ccpu386_test_nest_irq;
static IU16 mvdm_host_ccpu386_test_delivered[5];
static void mvdm_host_ccpu386_test_irq_consumer(void);
BOOL host_hwint_hook(IS32 vector) {
  assert(vector == mvdm_host_ccpu386_test_ack_result); ++mvdm_host_ccpu386_test_hook_calls;
  if (mvdm_host_ccpu386_test_nest_irq && vector == 9) {
    mvdm_host_ccpu386_test_ack_result = 10;
    c_cpu_raise_event(CPU_HW_INT_MASK);
    mvdm_host_ccpu386_test_irq_consumer();
    mvdm_host_ccpu386_test_ack_result = 9;
  }
  return mvdm_host_ccpu386_test_hook_handled;
}
static int EXT, CCPU_save_EIP;
#define EXTERNAL 1
#define GET_EIP() 0
#undef SYNCH_TICK
#define SYNCH_TICK() ((void)0)
static IS32 ica_intack(IU32 *hook) {
  (void)hook; ++mvdm_host_ccpu386_test_acknowledges;
  if (mvdm_host_ccpu386_test_reassert) c_cpu_raise_event(CPU_HW_INT_MASK);
  return mvdm_host_ccpu386_test_ack_result;
}
static void do_intrupt(IU16 vector, int a, int b, IU16 c) {
  (void)a; (void)b; (void)c; assert(mvdm_host_ccpu386_test_deliveries < sizeof(mvdm_host_ccpu386_test_delivered)/sizeof(mvdm_host_ccpu386_test_delivered[0]));
  mvdm_host_ccpu386_test_delivered[mvdm_host_ccpu386_test_deliveries++] = vector;
}
static void mvdm_host_ccpu386_test_irq_consumer(void) {
#include "event-irq.inc"
NEXT_INST: ;
 }
/* Serial replay of the producer interval after the consumer's snapshot.
 * This proves the source-order counterexample, not its frequency in a guest
 * or the maximum delay before a later quick-event tick. */
typedef unsigned long IUH;
#include "../../../../../src/mvdm-host/softpc.new/base/ccpu386/cpuint_c.h"
typedef enum CPU_INT_TYPE CPU_INT_TYPE;
static unsigned mvdm_host_ccpu386_test_signals;
static void mvdm_softpc_ccpu_wait_signal(void) { ++mvdm_host_ccpu386_test_signals; }
#include "event-producer.inc"
static int mvdm_host_ccpu386_test_publish_after_snapshot;
static IUM32 mvdm_host_ccpu386_test_controlled_snapshot(void) {
  IUM32 observed = cpu_interrupt_map;
  if (mvdm_host_ccpu386_test_publish_after_snapshot) {
    mvdm_host_ccpu386_test_publish_after_snapshot = 0;
    c_cpu_interrupt(CPU_TIMER_TICK, 0);
  }
  return observed;
}
static void mvdm_host_ccpu386_test_quick_arm(void) {
  int start_trap = 0, nr_inst_break = 0;
#define cpu_interrupt_map mvdm_host_ccpu386_test_controlled_snapshot()
#include "event-quick-arm.inc"
#undef cpu_interrupt_map
}
static void mvdm_host_ccpu386_test_quick_arm_interleaving(void) {
  cpu_interrupt_map = 0; quick_mode = FALSE; mvdm_host_ccpu386_test_signals = 0;
  c_cpu_interrupt(CPU_TIMER_TICK, 0);
  mvdm_host_ccpu386_test_quick_arm();
  assert(!quick_mode && mvdm_host_ccpu386_test_signals == 1);
  assert(c_cpu_take_event(CPU_SIGALRM_EXCEPTION_MASK));
  mvdm_host_ccpu386_test_publish_after_snapshot = 1;
  mvdm_host_ccpu386_test_quick_arm();
  assert(quick_mode && mvdm_host_ccpu386_test_signals == 2);
  assert(cpu_interrupt_map & CPU_SIGALRM_EXCEPTION_MASK);
  /* The event bit survives; the overwritten quick hint delays reaching
   * the normal consumer rather than consuming or clearing the event. */
  assert(c_cpu_take_event(CPU_SIGALRM_EXCEPTION_MASK));
  quick_mode = FALSE;
  mvdm_host_ccpu386_test_quick_arm();
  assert(quick_mode);
  c_cpu_interrupt(CPU_TIMER_TICK, 0);
  assert(!quick_mode && mvdm_host_ccpu386_test_signals == 3);
  assert(c_cpu_take_event(CPU_SIGALRM_EXCEPTION_MASK));
  puts("QUICK_ARM before=slow between=quick_with_pending after=slow pending_preserved=1 source_replay=1");
}
/* The actual quick-event tick shared with the HALT consumer above.
 * No elapsed-time bound follows from a count of guest instruction ticks. */
static void mvdm_host_ccpu386_test_quick_escape_contract(void) {
  unsigned i, count;
  assert(c_cpu_q_ev_get_calibration() == 0);
  for (count = 1; count <= 7; count += 6) {
    cpu_interrupt_map = CPU_SIGALRM_EXCEPTION_MASK;
    quick_mode = TRUE; cpu_heartbeat = count; mvdm_host_ccpu386_test_quick_dispatches = 0;
    for (i = 1; i < count; ++i) {
      QUICK_EVENT_TICK();
      assert(quick_mode && !mvdm_host_ccpu386_test_quick_dispatches && cpu_heartbeat == count-i);
    }
    QUICK_EVENT_TICK();
    assert(!quick_mode && mvdm_host_ccpu386_test_quick_dispatches == 1 && cpu_heartbeat == 0);
    assert(c_cpu_q_ev_get_calibration() == count);
    assert(c_cpu_q_ev_get_calibration() == 0);
    assert(c_cpu_take_event(CPU_SIGALRM_EXCEPTION_MASK));
  }
  cpu_interrupt_map = CPU_SIGALRM_EXCEPTION_MASK;
  quick_mode = TRUE; cpu_heartbeat = 0; mvdm_host_ccpu386_test_quick_dispatches = 0;
  for (i = 0; i < 1000; ++i) { QUICK_EVENT_TICK(); }
  assert(quick_mode && !mvdm_host_ccpu386_test_quick_dispatches && cpu_heartbeat == 0);
  assert(c_cpu_q_ev_get_calibration() == 1000);
  assert(c_cpu_q_ev_get_calibration() == 0);
  assert(cpu_interrupt_map & CPU_SIGALRM_EXCEPTION_MASK);
  /* A subsequent real producer clears the hint even with no quick event. */
  c_cpu_interrupt(CPU_TIMER_TICK, 0);
  assert(!quick_mode && c_cpu_take_event(CPU_SIGALRM_EXCEPTION_MASK));
  puts("QUICK_ESCAPE counts=1,7 dispatches=2 zero_ticks=1000 zero_dispatches=0 later_producer_exits=1");
}
int main(void) {
  mvdm_host_ccpu386_test_quick_arm_interleaving();
  mvdm_host_ccpu386_test_quick_escape_contract();
  cpu_interrupt_map = 0; mvdm_host_ccpu386_test_steps = 0;
  cpu_heartbeat = 3; mvdm_host_ccpu386_test_quick_dispatches = 0;
  mvdm_host_ccpu386_test_halt_consumer(); /* Two nonempty ticks must not enter the idle wait. */
  assert(mvdm_host_ccpu386_test_steps == 3 && mvdm_host_ccpu386_test_quick_dispatches == 1 && cpu_heartbeat == 0);
  assert(c_cpu_q_ev_get_calibration() > 0);
  assert(c_cpu_q_ev_get_calibration() == 0);
  mvdm_host_ccpu386_test_reset_consumer();
  if (mvdm_host_ccpu386_test_resets != 1 || (cpu_interrupt_map & CPU_RESET_EXCEPTION_MASK)) {
    fputs("FAIL: HALT consumed RESET before normal reset handler\n", stderr); return 1;
  }
  mvdm_host_ccpu386_test_reset_consumer(); assert(mvdm_host_ccpu386_test_resets == 1);
  c_cpu_raise_event(CPU_RESET_EXCEPTION_MASK | CPU_SIGALRM_EXCEPTION_MASK);
  mvdm_host_ccpu386_test_reset_consumer(); assert(mvdm_host_ccpu386_test_resets == 2);
  assert(cpu_interrupt_map & CPU_SIGALRM_EXCEPTION_MASK);
  mvdm_host_ccpu386_test_timer_consumer(); assert(mvdm_host_ccpu386_test_ticks == 1);
  mvdm_host_ccpu386_test_timer_consumer(); assert(mvdm_host_ccpu386_test_ticks == 1);
  c_cpu_interrupt(CPU_HW_INT, 0);
  c_cpu_interrupt(CPU_SAD_INT, 0);
  assert(cpu_interrupt_map == (CPU_HW_INT_MASK | CPU_SAD_EXCEPTION_MASK));
  mvdm_host_ccpu386_test_timer_consumer(); mvdm_host_ccpu386_test_timer_consumer();
  assert(mvdm_host_ccpu386_test_sad == 1 && cpu_interrupt_map == CPU_HW_INT_MASK);
  assert(c_cpu_take_event(CPU_HW_INT_MASK));
  c_cpu_interrupt(CPU_HW_INT, 0); mvdm_host_ccpu386_test_interrupt_enabled = 1;
  mvdm_host_ccpu386_test_steps = 0; mvdm_host_ccpu386_test_halt_consumer(); assert(mvdm_host_ccpu386_test_steps == 0);
  assert(cpu_interrupt_map & CPU_HW_INT_MASK);
  assert(c_cpu_take_event(CPU_HW_INT_MASK));
  assert(!c_cpu_take_event(CPU_HW_INT_MASK));
  c_cpu_interrupt(CPU_HW_INT, 0); mvdm_host_ccpu386_test_interrupt_enabled = 0;
  mvdm_host_ccpu386_test_steps = 0; mvdm_host_ccpu386_test_halt_consumer(); /* masked INTR stays pending until RESET */
  assert(mvdm_host_ccpu386_test_steps == 1 && cpu_interrupt_map == (CPU_HW_INT_MASK | CPU_RESET_EXCEPTION_MASK));
  mvdm_host_ccpu386_test_reset_consumer(); assert(cpu_interrupt_map == CPU_HW_INT_MASK);
  mvdm_host_ccpu386_test_irq_consumer(); assert(mvdm_host_ccpu386_test_acknowledges == 0 && cpu_interrupt_map & CPU_HW_INT_MASK);
  mvdm_host_ccpu386_test_interrupt_enabled = 1; mvdm_host_ccpu386_test_ack_result = -1; mvdm_host_ccpu386_test_irq_consumer();
  assert(mvdm_host_ccpu386_test_acknowledges == 1 && mvdm_host_ccpu386_test_deliveries == 0);
  c_cpu_raise_event(CPU_HW_INT_MASK); mvdm_host_ccpu386_test_ack_result = 9; mvdm_host_ccpu386_test_reassert = 1;
  mvdm_host_ccpu386_test_irq_consumer(); assert(mvdm_host_ccpu386_test_acknowledges == 2 && mvdm_host_ccpu386_test_deliveries == 1);
  assert(cpu_interrupt_map & CPU_HW_INT_MASK);
  mvdm_host_ccpu386_test_reassert = 0; mvdm_host_ccpu386_test_irq_consumer(); assert(mvdm_host_ccpu386_test_deliveries == 2);
  assert(mvdm_host_ccpu386_test_hook_calls == 2);
  mvdm_host_ccpu386_test_hook_handled = 1; c_cpu_raise_event(CPU_HW_INT_MASK);
  mvdm_host_ccpu386_test_irq_consumer(); assert(mvdm_host_ccpu386_test_hook_calls == 3 && mvdm_host_ccpu386_test_deliveries == 2);
  assert(mvdm_host_ccpu386_test_delivered[0] == 9 && mvdm_host_ccpu386_test_delivered[1] == 9);
  mvdm_host_ccpu386_test_hook_handled = 0; mvdm_host_ccpu386_test_ack_result = 255;
  c_cpu_raise_event(CPU_HW_INT_MASK); mvdm_host_ccpu386_test_irq_consumer();
  assert(mvdm_host_ccpu386_test_deliveries == 3 && mvdm_host_ccpu386_test_delivered[2] == 255);
  /* Force a nested acknowledgement before the outer hook declines. */
  mvdm_host_ccpu386_test_nest_irq = 1; mvdm_host_ccpu386_test_ack_result = 9;
  c_cpu_raise_event(CPU_HW_INT_MASK); mvdm_host_ccpu386_test_irq_consumer();
  assert(mvdm_host_ccpu386_test_deliveries == 5 && mvdm_host_ccpu386_test_delivered[3] == 10 && mvdm_host_ccpu386_test_delivered[4] == 9);
  assert(mvdm_host_ccpu386_test_hook_calls == 6 && !(cpu_interrupt_map & CPU_HW_INT_MASK));
  cpu_interrupt_map=0;
  c_cpu_interrupt(CPU_SIGIO_EVENT, 0); mvdm_host_ccpu386_test_reset_consumer();
  assert(mvdm_host_ccpu386_test_io_calls==1 && !(cpu_interrupt_map & CPU_SIGIO_EXCEPTION_MASK));
  mvdm_host_ccpu386_test_reset_consumer(); assert(mvdm_host_ccpu386_test_io_calls==1);
  mvdm_host_ccpu386_test_io_reassert=1; c_cpu_raise_event(CPU_SIGIO_EXCEPTION_MASK); mvdm_host_ccpu386_test_reset_consumer();
  assert(mvdm_host_ccpu386_test_io_calls==2 && (cpu_interrupt_map & CPU_SIGIO_EXCEPTION_MASK));
  mvdm_host_ccpu386_test_reset_consumer(); assert(mvdm_host_ccpu386_test_io_calls==3);
  c_cpu_raise_event(CPU_RESET_EXCEPTION_MASK | CPU_SIGIO_EXCEPTION_MASK);
  mvdm_host_ccpu386_test_halt_consumer(); assert(mvdm_host_ccpu386_test_io_calls==3);
  mvdm_host_ccpu386_test_reset_consumer(); assert(mvdm_host_ccpu386_test_io_calls==3 && (cpu_interrupt_map & CPU_SIGIO_EXCEPTION_MASK));
  mvdm_host_ccpu386_test_reset_consumer(); assert(mvdm_host_ccpu386_test_io_calls==4);
  cpu_interrupt_map=0; mvdm_host_ccpu386_test_steps=0;
  c_cpu_raise_event(CPU_SIGIO_EXCEPTION_MASK); mvdm_host_ccpu386_test_halt_consumer(); assert(mvdm_host_ccpu386_test_io_calls==5);
  mvdm_host_ccpu386_test_reset_consumer();
  puts("PASS: extracted HALT/RESET/timer/SAD/INTR/SIGIO and IRQ callback-boundary consumers; not full CPU/PIC execution");
  return 0;
}
