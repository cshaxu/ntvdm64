#include "task_observation.h"
#include "common/base-srv/base_rpc_client_interface.h"

/* CPU callbacks never wait for RPC. Only a completed send releases drain. */
static DWORD WINAPI ntvdm_exe_send_facts(void *arg)
{
    ntvdm_exe_worker_task_observer *q = arg;
    HANDLE events[] = {q->stop, q->wake};
    while (WaitForMultipleObjects(2, events, FALSE, INFINITE) == WAIT_OBJECT_0 + 1) {
        while (WaitForSingleObject(q->stop, 0) == WAIT_TIMEOUT) {
            common_dos_observation fact = {0};
            AcquireSRWLockExclusive(&q->lock);
            BOOL queued = q->read != q->write;
            BOOL gap = InterlockedExchange(&q->gap, 0);
            if (queued) fact = q->fifo[q->read++ % NTVDM_EXE_WORKER_OBSERVATION_CAPACITY];
            else SetEvent(q->drained);
            ReleaseSRWLockExclusive(&q->lock);
            if (!queued && !gap) break;
            if (!queued) fact.event = COMMON_PROTOCOL_DOS_OBSERVATION_GAP;
            if (common_base_srv_client_observe_dos_event(&fact, gap, q->stop))
                InterlockedExchange(&q->gap, 1);
            if (!queued) break;
        }
    }
    return 0;
}

BOOL ntvdm_exe_worker_task_observer_offer(ntvdm_exe_worker_task_observer *q, const common_dos_observation *fact)
{
    BOOL accepted = FALSE;
    if (TryAcquireSRWLockExclusive(&q->lock)) {
        if (q->write - q->read < NTVDM_EXE_WORKER_OBSERVATION_CAPACITY) {
            if (q->write == q->read) ResetEvent(q->drained);
            q->fifo[q->write++ % NTVDM_EXE_WORKER_OBSERVATION_CAPACITY] = *fact;
            accepted = TRUE;
        }
        ReleaseSRWLockExclusive(&q->lock);
    }
    if (!accepted) InterlockedExchange(&q->gap, 1);
    SetEvent(q->wake);
    return accepted;
}

DWORD ntvdm_exe_worker_task_observer_drain(ntvdm_exe_worker_task_observer *q)
{
    HANDLE done[] = {q->drained, q->thread};
    DWORD status = WaitForMultipleObjects(2, done, FALSE, INFINITE);
    if (status == WAIT_FAILED) return GetLastError();
    return status == WAIT_OBJECT_0 ? 0 : ERROR_OPERATION_ABORTED;
}

void ntvdm_exe_worker_task_observer_stop(ntvdm_exe_worker_task_observer *q)
{
    if (q->thread) {
        SetEvent(q->stop);
        if (WaitForSingleObject(q->thread, INFINITE) != WAIT_OBJECT_0)
            RaiseFailFastException(NULL, NULL, 0);
        CloseHandle(q->thread);
    }
    if (q->drained) CloseHandle(q->drained);
    if (q->wake) CloseHandle(q->wake);
    if (q->stop) CloseHandle(q->stop);
    ZeroMemory(q, sizeof(*q));
}

DWORD ntvdm_exe_worker_task_observer_start(ntvdm_exe_worker_task_observer *q)
{
    if (!q) return ERROR_INVALID_PARAMETER;
    ZeroMemory(q, sizeof(*q));
    q->stop = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (q->stop) q->wake = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (q->wake) q->drained = CreateEventW(NULL, TRUE, TRUE, NULL);
    if (q->drained) q->thread = CreateThread(NULL, 0, ntvdm_exe_send_facts, q, 0, NULL);
    if (q->thread) return 0;
    DWORD error = GetLastError();
    ntvdm_exe_worker_task_observer_stop(q);
    return error;
}
