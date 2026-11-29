#include <windows.h>
#include <stdio.h>

extern void InitializeIcaLock(void);
extern void host_ica_lock(void);
extern void host_ica_unlock(void);
extern void ica_RestartInterrupts(ULONG mask);
extern void DelayIrqQuickEvent(long irq);
extern ULONG DelayIrqLine;

BOOL VDMForWOW = FALSE;
static volatile LONG entered;
static volatile LONG unexpected_call;
static unsigned scans[2], dispatches[2], pending[2];
static ULONG expected_delay;
static int irq_test;

/* Link the real nt_eoi object. Only the PIC scan/dispatch witness below is
 * enabled for delayed-IRQ cases; other outbound operations remain forbidden. */
void host_clear_hw_int(void) { InterlockedExchange(&unexpected_call, 1); }
void ActivityCheckAfterTimeSlice(void) { InterlockedExchange(&unexpected_call, 1); }
void delete_q_event(void) { InterlockedExchange(&unexpected_call, 1); }
int add_q_event_i(void) { InterlockedExchange(&unexpected_call, 1); return 0; }
int ica_scan_irr(unsigned adapter)
{
    unsigned available, line;
    if (!irq_test || adapter > 1 || DelayIrqLine != expected_delay) {
        InterlockedExchange(&unexpected_call, 1);
        return 0;
    }
    ++scans[adapter];
    available = pending[adapter] & ~(DelayIrqLine >> (adapter * 8)) & 255u;
    for (line = 0; line != 8; ++line)
        if (available & (1u << line)) return 0x80 | line;
    return 0;
}
void ica_interrupt_cpu(unsigned adapter, unsigned line)
{
    if (!irq_test || adapter > 1 || line > 7 ||
        !(pending[adapter] & (1u << line))) {
        InterlockedExchange(&unexpected_call, 1);
        return;
    }
    ++dispatches[adapter];
}
void ica_eoi(void) { InterlockedExchange(&unexpected_call, 1); }
void ica_clear_int(void) { InterlockedExchange(&unexpected_call, 1); }
void ica_hw_interrupt(void) { InterlockedExchange(&unexpected_call, 1); }
void *Start_of_M_area;
void *VirtualIca;
LARGE_INTEGER CurrHeartBeat;

int DisplayErrorTerm(int error, DWORD os_error, char *file, int line)
{
    (void)error; (void)os_error; (void)file; (void)line;
    return 0;
}

VOID TerminateVDM(VOID)
{
    ExitProcess(99u);
}

static DWORD WINAPI lock_worker(LPVOID parameter)
{
    (void)parameter;
    host_ica_lock();
    InterlockedExchange(&entered, 1);
    host_ica_unlock();
    return 0u;
}

static int release_case(ULONG release, unsigned master, unsigned slave,
                        unsigned scan_master, unsigned scan_slave,
                        unsigned send_master, unsigned send_slave, int quick)
{
    unsigned irq = 0;
    DelayIrqLine = 0xffffu;
    expected_delay = DelayIrqLine;
    pending[0] = master; pending[1] = slave;
    scans[0] = scans[1] = dispatches[0] = dispatches[1] = 0;
    irq_test = 1;
    /* Pending input must remain blocked until the release callback. */
    if (ica_scan_irr(0) || ica_scan_irr(1)) return 0;
    scans[0] = scans[1] = 0;
    expected_delay &= ~release;
    if (quick) {
        while ((1u << irq) != release) ++irq;
        DelayIrqQuickEvent(irq);
    } else {
        ica_RestartInterrupts(release);
    }
    irq_test = 0;
    if (DelayIrqLine != expected_delay || scans[0] != scan_master ||
        scans[1] != scan_slave || dispatches[0] != send_master ||
        dispatches[1] != send_slave || unexpected_call) {
        fprintf(stderr, "release=%04lx scans=%u,%u dispatch=%u,%u\n",
                release, scans[0], scans[1], dispatches[0], dispatches[1]);
        return 0;
    }
    return 1;
}

int main(void)
{
    HANDLE worker;
    DWORD exit_code = 0u;

    InitializeIcaLock();
    host_ica_lock();
    worker = CreateThread(NULL, 0u, lock_worker, NULL, 0u, NULL);
    if (worker == NULL) return 1;
    Sleep(25u);
    if (InterlockedCompareExchange(&entered, 0, 0) != 0) return 2;
    host_ica_unlock();
    if (WaitForSingleObject(worker, 5000u) != WAIT_OBJECT_0 ||
        !GetExitCodeThread(worker, &exit_code) || exit_code != 0u ||
        InterlockedCompareExchange(&entered, 0, 0) != 1 ||
        InterlockedCompareExchange(&unexpected_call, 0, 0) != 0) return 3;
    CloseHandle(worker);
    if (!release_case(1u << 5, 32, 0, 1, 0, 1, 0, 1) ||
        !release_case(1u << 7, 128, 0, 1, 0, 1, 0, 1) ||
        !release_case(1u << 8, 0, 1, 0, 1, 0, 1, 1) ||
        !release_case(1u << 15, 0, 128, 0, 1, 0, 1, 1) ||
        !release_case(0x0120, 32, 1, 0, 1, 0, 1, 0) ||
        !release_case(0x0120, 32, 0, 1, 1, 1, 0, 0) ||
        !release_case(0x0020, 0, 0, 1, 0, 0, 0, 0) ||
        !release_case(0, 32, 1, 0, 0, 0, 0, 0)) return 4;
    puts("PASS: ICA lock and 8 delayed IRQ release cases");
    return 0;
}
