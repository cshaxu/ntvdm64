#include <windows.h>
#define NtWaitForSingleObject mvdm_host_host_test_sdk_wait_for_single_object
#include <winternl.h>
#undef NtWaitForSingleObject

#include "compat/include/thread_start_compat.h"

extern NTSTATUS DelayHeartBeat(LONG delay);
extern HANDLE hHBResumeEvent;
extern HANDLE hHBSuspendEvent;



/* These are outbound forms in other original heartbeat functions in the
 * explicitly linked translation unit.  The DelayHeartBeat test asserts none
 * is reached; production composition supplies their original owners. */
void DisplayErrorTerm(void) { ExitProcess(91u); }
void TerminateVDM(void) { ExitProcess(92u); }
void InitSound(void) { ExitProcess(93u); }
void ReinitIdealTime(void) { ExitProcess(94u); }
void rtc_init(void) { ExitProcess(95u); }
void RtcTick(void) { ExitProcess(96u); }
void q_event_init(void) { ExitProcess(97u); }
void quick_tick_recalibrate(void) { ExitProcess(98u); }
void host_ica_lock(void) { ExitProcess(99u); }
void host_ica_unlock(void) { ExitProcess(100u); }
void time_tick(void) { ExitProcess(101u); }
void cpu_interrupt(void) { ExitProcess(102u); }
void WOWIdle(void) { ExitProcess(103u); }
void DemHeartBeat(void) { ExitProcess(104u); }
void time_strobe(void) { ExitProcess(105u); }
void PlayContinuousTone(void) { ExitProcess(106u); }
void host_com_heart_beat(void) { ExitProcess(107u); }
void host_lpt_heart_beat(void) { ExitProcess(108u); }
void host_flpy_heart_beat(void) { ExitProcess(109u); }
void PrioWaitIfIdle(void) { ExitProcess(110u); }
void c_cpu_interrupt(void) { ExitProcess(111u); }
void idetect(void) { ExitProcess(112u); }
void GetScaleEvent(void) { ExitProcess(113u); }
/* STATUS_ALERTED termination falls outside the suspend/resume case. */
BOOL WINAPI MvdmCloseConsoleHandle(HANDLE handle)
{
    (void)handle;
    ExitProcess(117u);
}
VOID WINAPI compat_runtime_exit_thread(DWORD code)
{
    (void)code;
    ExitProcess(118u);
}
HANDLE compat_runtime_create_thread_named(LPSECURITY_ATTRIBUTES attributes,
    SIZE_T stack_bytes, lib_win32_thread_entry start_routine,
    LPVOID parameter, DWORD flags, LPDWORD thread_id, const char *source_name)
{
    (void)attributes; (void)stack_bytes; (void)start_routine;
    (void)parameter; (void)flags; (void)thread_id; (void)source_name;
    ExitProcess(114u);
    return NULL;
}
void (*timer_tick_func)(void);
void *working_video_funcs;
void *sc;
BOOL VDMForWOW;
DWORD dwWNTPifFlags;
UCHAR WNTPifFgPr;
UCHAR WNTPifBgPr;
/* host_init_bda_timer is another original form in nt_timer.c, outside this
 * DelayHeartBeat-only exercise.  Supply its CCPU-owned anchor solely so the
 * linker can retain the unchanged original translation unit; any use here is
 * a test failure because no backing guest-memory route is being claimed. */
unsigned char *Start_of_M_area = NULL;

/* Link the unchanged timer object to a deterministic two-step wait. */
static unsigned mvdm_host_host_test_step;
static NTSTATUS mvdm_host_host_test_suspend_result;
NTSTATUS NTAPI NtWaitForSingleObject(HANDLE event, BOOLEAN alertable, PLARGE_INTEGER timeout)
{
    if (!alertable) ExitProcess(119);
    if (++mvdm_host_host_test_step == 1) {
        if (event != hHBSuspendEvent || !timeout || timeout->QuadPart != -500000000LL)
            ExitProcess(120);
        return mvdm_host_host_test_suspend_result;
    }
    if (mvdm_host_host_test_step != 2 || event != hHBResumeEvent || timeout) ExitProcess(121);
    return STATUS_SUCCESS;
}

int main(void)
{
    hHBSuspendEvent = &hHBSuspendEvent;
    hHBResumeEvent = &hHBResumeEvent;
    mvdm_host_host_test_suspend_result = STATUS_TIMEOUT;
    if (DelayHeartBeat(50000000) != STATUS_TIMEOUT || mvdm_host_host_test_step != 1) return 1;
    mvdm_host_host_test_step = 0;
    mvdm_host_host_test_suspend_result = STATUS_SUCCESS;
    if (DelayHeartBeat(50000000) != STATUS_SUCCESS || mvdm_host_host_test_step != 2) return 2;
    return 0;
}
