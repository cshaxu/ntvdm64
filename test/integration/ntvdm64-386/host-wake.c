#include "compat/vm/mvdm_vm_bridge_interface.h"
#include "diagnostic-post.h"
#include "compat/vm/mvdm_vm_wake_interface.h"
#include "compat/vm/mvdm_vm_notification_interface.h"
#include <windows.h>

/* Integration-only link seam. Compile the production notification object
 * with its BOP entry renamed to mvdm_vm_bridge_bop_direct, then link this
 * object before the production archives. No product build selects this file.
 * Only the witness's single targeted publish moves to a native thread; the
 * queue, ICA, PIC, CCPU and guest driver remain the real implementations. */
extern void mvdm_vm_bridge_bop_direct(uint32_t, uint32_t,
    uint32_t, uint32_t, int, compat_vm_bridge_result *);
extern void host_ica_lock(void);
extern void host_ica_unlock(void);
extern void ica_hw_interrupt_cancel(ULONG, ULONG);
extern BOOL RegisterEOIHook(int, void (*)(int, int));
extern BOOL RemoveEOIHook(int, void (*)(int, int));
extern WORD VDDReserveIrqLine(HANDLE, WORD);
extern BOOL VDDReleaseIrqLine(HANDLE, WORD);
static void (*notification_hook)(int, int);
static LONG cancelled;
static void observe_eoi(int irq, int count)
{
    if (count == -1) InterlockedIncrement(&cancelled);
    notification_hook(irq, count);
}
BOOL test_register_eoi(int irq, void (*hook)(int, int))
{
    if (!RegisterEOIHook(irq, observe_eoi)) return FALSE;
    notification_hook = hook;
    return TRUE;
}
BOOL test_remove_eoi(int irq, void (*hook)(int, int))
{
    if (hook != notification_hook || !RemoveEOIHook(irq, observe_eoi)) return FALSE;
    notification_hook = NULL;
    return TRUE;
}

static struct {
    uint32_t vm;
    uint64_t generation;
    HANDLE thread;
    WORD irq;
} producer;

static DWORD WINAPI publish(void *unused)
{
    DWORD error;
    LONG before;
    (void)unused;
    /* Force cancellation while the real IRQ is pending, before CCPU can
     * consume it. The original EOI cancellation hook must rearm the work. */
    host_ica_lock();
    before = cancelled;
    error = compat_vm_wake_publish(producer.vm, producer.generation);
    if (!error) ica_hw_interrupt_cancel(producer.irq >> 3, producer.irq & 7);
    if (!error && cancelled == before) error = ERROR_INVALID_STATE;
    host_ica_unlock();
    return error;
}

void compat_vm_bridge_bop(uint32_t operation,
    uint32_t low, uint32_t high, uint32_t vm, int protected_ring0,
    compat_vm_bridge_result *result)
{
    DWORD error;
    uint64_t generation = ((uint64_t)high << 32) | low;
    compat_vm_wake_identity abandoned;
    if (!protected_ring0)
    {
        mvdm_vm_bridge_bop_direct(operation, low, high,
            vm, protected_ring0, result);
        return;
    }
    if (operation == 248)
    {
        diagnostic_post(operation, vm, generation, result);
        return;
    }
    if (operation == 5) {
        host_ica_lock();
        if (compat_vm_notification_snapshot(NULL)) {
            host_ica_unlock();
            mvdm_vm_bridge_bop_direct(operation, low, high, vm, protected_ring0, result);
            return;
        }
        /* The retirement witness has no other queued work. Create a pending
         * completion before the actual guest lifecycle call retires its VM;
         * it must disappear and later completion must be rejected. */
        if (compat_vm_wake_publish(vm, generation))
            ExitProcess(ERROR_INVALID_STATE);
        mvdm_vm_bridge_bop_direct(operation, low, high,
            vm, protected_ring0, result);
        if (result->status ||
            compat_vm_wake_publish(vm, generation) != ERROR_NOT_FOUND ||
            compat_vm_wake_take(&abandoned) != ERROR_NO_MORE_ITEMS)
            ExitProcess(ERROR_INVALID_STATE);
        host_ica_unlock();
        return;
    }
    if (operation == 249) {
        ZeroMemory(result, sizeof(*result));
        if (producer.thread) {
            result->status = ERROR_ALREADY_EXISTS;
            return;
        }
        producer.vm = vm;
        producer.generation = ((uint64_t)high << 32) | low;
        producer.thread = CreateThread(NULL, 0, publish, NULL, 0, NULL);
        result->status = producer.thread ? ERROR_SUCCESS : GetLastError();
        return;
    }
    if (operation == 3 && producer.thread) {
        /* No join on the CPU thread. Guest normal exit occurs only after
         * the wake was consumed; also verify the producer has returned.
         * A live/failed producer is a failed witness, never a success. */
        if (WaitForSingleObject(producer.thread, 0) != WAIT_OBJECT_0 ||
            !GetExitCodeThread(producer.thread, &error) || error)
            ExitProcess(ERROR_INVALID_STATE);
        CloseHandle(producer.thread);
        producer.thread = NULL;
    }
    mvdm_vm_bridge_bop_direct(operation, low, high,
        vm, protected_ring0, result);
    if (operation == 0 && !result->status) producer.irq = (WORD)result->value;
    if (operation == 3 && !result->status) {
        host_ica_lock();
        if (VDDReserveIrqLine(&producer, producer.irq) != producer.irq ||
            !RegisterEOIHook(producer.irq, observe_eoi) ||
            !RemoveEOIHook(producer.irq, observe_eoi) ||
            !VDDReleaseIrqLine(&producer, producer.irq))
            ExitProcess(ERROR_INVALID_STATE);
        host_ica_unlock();
    }
    return;
}
