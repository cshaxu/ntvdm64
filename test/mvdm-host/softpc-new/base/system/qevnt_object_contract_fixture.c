/* Controlled host-boundary witness for the actual selected qevnt.obj.
 * This is not a guest or wall-clock integration test. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

#include "mvdm-host/softpc.new/host/inc/host_qev.h"
#ifndef MVDM_QEV_EXPECT_HANDLE_BYTES
#define MVDM_QEV_EXPECT_HANDLE_BYTES 8
#endif
typedef char mvdm_host_system_test_qev_handle_abi_check[(sizeof(q_ev_handle) == MVDM_QEV_EXPECT_HANDLE_BYTES) ? 1 : -1];
typedef char mvdm_host_system_test_qev_pointer_abi_check[(sizeof(void *) == 4) ? 1 : -1];
typedef q_ev_handle mvdm_host_system_test_qhandle;
typedef void (*mvdm_host_system_test_qcallback)(long);
extern void q_event_init(void);
extern mvdm_host_system_test_qhandle add_q_event_t(mvdm_host_system_test_qcallback, unsigned long, long);
extern mvdm_host_system_test_qhandle add_q_event_i(mvdm_host_system_test_qcallback, unsigned long, long);
extern void delete_q_event(mvdm_host_system_test_qhandle);
extern void dispatch_q_event(void);

static unsigned mvdm_host_system_test_checks, mvdm_host_system_test_failures, mvdm_host_system_test_calls;
static long mvdm_host_system_test_values[32];
static unsigned mvdm_host_system_test_lock_depth, mvdm_host_system_test_unlock_errors;
static ULONG mvdm_host_system_test_cpu_count;
static LONGLONG mvdm_host_system_test_now = 100000;
static LONG mvdm_host_system_test_outstanding;
static int mvdm_host_system_test_fail_allocation;

#define MVDM_HOST_SYSTEM_TEST_CHECK(x) do { ++mvdm_host_system_test_checks; if (!(x)) { ++mvdm_host_system_test_failures; \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); } } while (0)

/* Deliberately bind the real object's allocator boundary. No queue algorithm
 * is copied into the fixture. HeapAlloc avoids recursive CRT allocation. */
void * __cdecl malloc(size_t bytes)
{
    void *p;
    if (mvdm_host_system_test_fail_allocation) return NULL;
    p = HeapAlloc(GetProcessHeap(), 0, bytes);
    if (p) InterlockedIncrement(&mvdm_host_system_test_outstanding);
    return p;
}
void __cdecl free(void *p)
{
    if (p) {
        HeapFree(GetProcessHeap(), 0, p);
        InterlockedDecrement(&mvdm_host_system_test_outstanding);
    }
}
void host_ica_lock(void) { ++mvdm_host_system_test_lock_depth; }
void host_ica_unlock(void)
{
    if (!mvdm_host_system_test_lock_depth) ++mvdm_host_system_test_unlock_errors;
    else --mvdm_host_system_test_lock_depth;
}
void host_TimeStamp(PLARGE_INTEGER value) { value->QuadPart = mvdm_host_system_test_now; }
ULONG host_get_jump_restart(void) { return 100; }
static ULONG mvdm_host_system_test_calibration_ticks; ULONG host_get_q_calib_val(void) { ULONG n=mvdm_host_system_test_calibration_ticks; mvdm_host_system_test_calibration_ticks=0; return n; }
void c_cpu_q_ev_set_count(ULONG value) { mvdm_host_system_test_cpu_count = value; }
ULONG c_cpu_q_ev_get_count(void) { return mvdm_host_system_test_cpu_count; }

static void mvdm_host_system_test_receive(long value)
{
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_lock_depth == 0); /* qevnt releases ICA before invoking caller. */
    if (mvdm_host_system_test_calls < sizeof(mvdm_host_system_test_values) / sizeof(mvdm_host_system_test_values[0])) mvdm_host_system_test_values[mvdm_host_system_test_calls] = value;
    ++mvdm_host_system_test_calls;
}
static mvdm_host_system_test_qhandle mvdm_host_system_test_cancel_during_callback;
static void mvdm_host_system_test_reenter(long value)
{
    mvdm_host_system_test_receive(value);
    delete_q_event(mvdm_host_system_test_cancel_during_callback);
    MVDM_HOST_SYSTEM_TEST_CHECK(add_q_event_t(mvdm_host_system_test_receive, 20, 42) != 1);
}

int main(void)
{
    mvdm_host_system_test_qhandle a, b, c, old;
    LONG baseline;
    unsigned before;
    q_event_init();
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_cpu_count == 0 && mvdm_host_system_test_lock_depth == 0);
    baseline = mvdm_host_system_test_outstanding;
    dispatch_q_event();
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_calls == 0 && mvdm_host_system_test_outstanding == baseline);

    a = add_q_event_t(mvdm_host_system_test_receive, 300, 3);
    b = add_q_event_t(mvdm_host_system_test_receive, 100, 1);
    c = add_q_event_t(mvdm_host_system_test_receive, 200, 2);
    MVDM_HOST_SYSTEM_TEST_CHECK(a != 1 && b != 1 && c != 1);
    MVDM_HOST_SYSTEM_TEST_CHECK(a != b && a != c && b != c);
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_outstanding == baseline + 3 && mvdm_host_system_test_cpu_count != 0);
    mvdm_host_system_test_now += 100; dispatch_q_event();
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_calls == 1 && mvdm_host_system_test_values[0] == 1);
    mvdm_host_system_test_now += 100; dispatch_q_event();
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_calls == 2 && mvdm_host_system_test_values[1] == 2);
    mvdm_host_system_test_now += 100; dispatch_q_event();
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_calls == 3 && mvdm_host_system_test_values[2] == 3);
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_cpu_count == 0 && mvdm_host_system_test_outstanding == baseline);

    a = add_q_event_t(mvdm_host_system_test_receive, 10, 10);
    b = add_q_event_t(mvdm_host_system_test_receive, 20, 20);
    c = add_q_event_t(mvdm_host_system_test_receive, 30, 30);
    delete_q_event(b); delete_q_event(a); delete_q_event(c);
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_cpu_count == 0 && mvdm_host_system_test_outstanding == baseline);
    before = mvdm_host_system_test_calls;
    delete_q_event(a); delete_q_event(0); delete_q_event(1);
    delete_q_event((mvdm_host_system_test_qhandle)0x123456789abcdef0LL);
    dispatch_q_event();
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_calls == before && mvdm_host_system_test_outstanding == baseline);

    /* A matching object pointer with a different ID must not retire it. */
    a = add_q_event_t(mvdm_host_system_test_receive, 10, 11);
    old = a ^ ((mvdm_host_system_test_qhandle)1 << 32);
    delete_q_event(old);
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_outstanding == baseline + 1);
    mvdm_host_system_test_now += 10; dispatch_q_event();
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_calls == before + 1 && mvdm_host_system_test_values[before] == 11);
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_outstanding == baseline);

    /* Init is calibration/init, not an invented blanket queue cancellation. */
    a = add_q_event_i(mvdm_host_system_test_receive, 10, 12);
    MVDM_HOST_SYSTEM_TEST_CHECK(a != 1);
    q_event_init();
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_outstanding == baseline + 1);
    mvdm_host_system_test_now += 10; dispatch_q_event();
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_values[mvdm_host_system_test_calls - 1] == 12 && mvdm_host_system_test_outstanding == baseline);

    a = add_q_event_t(mvdm_host_system_test_reenter, 10, 41);
    mvdm_host_system_test_cancel_during_callback = add_q_event_t(mvdm_host_system_test_receive, 30, 99);
    MVDM_HOST_SYSTEM_TEST_CHECK(a != 1 && mvdm_host_system_test_cancel_during_callback != 1);
    mvdm_host_system_test_now += 10; dispatch_q_event();
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_values[mvdm_host_system_test_calls - 1] == 41 && mvdm_host_system_test_outstanding == baseline + 1);
    mvdm_host_system_test_now += 20; dispatch_q_event();
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_values[mvdm_host_system_test_calls - 1] == 42 && mvdm_host_system_test_outstanding == baseline);

    mvdm_host_system_test_fail_allocation = 1;
    a = add_q_event_t(mvdm_host_system_test_receive, 10, 100);
    mvdm_host_system_test_fail_allocation = 0;
    MVDM_HOST_SYSTEM_TEST_CHECK(a == 1); /* Actual original non-MONITOR allocation-failure token. */
    before = mvdm_host_system_test_calls; dispatch_q_event();
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_calls == before && mvdm_host_system_test_outstanding == baseline && mvdm_host_system_test_cpu_count == 0);

    old = add_q_event_t(mvdm_host_system_test_receive, 50, 77);
    MVDM_HOST_SYSTEM_TEST_CHECK(old != 1 && mvdm_host_system_test_outstanding == baseline + 1);
    mvdm_host_system_test_fail_allocation = 1;
    a = add_q_event_t(mvdm_host_system_test_receive, 10, 100);
    mvdm_host_system_test_fail_allocation = 0;
    MVDM_HOST_SYSTEM_TEST_CHECK(a == 1 && mvdm_host_system_test_outstanding == baseline + 1);
    delete_q_event(old);
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_outstanding == baseline && mvdm_host_system_test_cpu_count == 0);

    a = add_q_event_t(mvdm_host_system_test_receive, 0, 13);
    MVDM_HOST_SYSTEM_TEST_CHECK(a != 1 && mvdm_host_system_test_outstanding == baseline + 1 && mvdm_host_system_test_calls == before);
    dispatch_q_event();
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_values[mvdm_host_system_test_calls - 1] == 13 && mvdm_host_system_test_outstanding == baseline);
    MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_lock_depth == 0 && mvdm_host_system_test_unlock_errors == 0);
    {
        extern void quick_tick_recalibrate(void);
        extern ULONG qevUsecPerIJC;
        extern ULONG calc_q_inst_for_time(ULONG);
        unsigned i;
        ULONG unchanged=qevUsecPerIJC;
        quick_tick_recalibrate();
        MVDM_HOST_SYSTEM_TEST_CHECK(qevUsecPerIJC==unchanged && mvdm_host_system_test_lock_depth==0);
        for(i=0;i<64;i++) { mvdm_host_system_test_now+=10000; mvdm_host_system_test_calibration_ticks=10000; quick_tick_recalibrate(); }
        MVDM_HOST_SYSTEM_TEST_CHECK(mvdm_host_system_test_calibration_ticks==0 && mvdm_host_system_test_lock_depth==0);
        MVDM_HOST_SYSTEM_TEST_CHECK(qevUsecPerIJC>=100 && qevUsecPerIJC<1000);
        MVDM_HOST_SYSTEM_TEST_CHECK(calc_q_inst_for_time(800)>80);
        printf("CALIBRATION ratio=%lu ticks800us=%lu\n",qevUsecPerIJC,calc_q_inst_for_time(800));
    }
    printf("QEVNT_OBJECT_CONTRACT checks=%u failures=%u callbacks=%u\n",
           mvdm_host_system_test_checks, mvdm_host_system_test_failures, mvdm_host_system_test_calls);
    return mvdm_host_system_test_failures ? 1 : 0;
}
