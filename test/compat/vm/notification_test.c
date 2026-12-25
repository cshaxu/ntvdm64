#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/vm/mvdm_vm_notification_interface.h"
#include <stdio.h>
#include <stdlib.h>

#define COMPAT_VM_TEST_CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static void (*compat_vm_test_eoi)(int, int);
static HANDLE compat_vm_test_owner;
static int compat_vm_test_depth, compat_vm_test_raises, compat_vm_test_cancels, compat_vm_test_busy;

static void compat_vm_test_lock(void) { ++compat_vm_test_depth; }
static void compat_vm_test_unlock(void) { COMPAT_VM_TEST_CHECK(compat_vm_test_depth > 0); --compat_vm_test_depth; }
static void compat_vm_test_occupied(int irq, int count) { (void)irq; (void)count; }

static WORD compat_vm_test_reserve(HANDLE handle, WORD irq)
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_depth && irq == 0xffff && handle);
    if (compat_vm_test_busy || compat_vm_test_owner) return 0xffff;
    compat_vm_test_owner = handle;
    return 15;
}

static BOOL compat_vm_test_release(HANDLE handle, WORD irq)
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_depth && irq == 15);
    if (handle != compat_vm_test_owner) return FALSE;
    compat_vm_test_owner = NULL;
    return TRUE;
}

static BOOL compat_vm_test_register_eoi(int irq, void (*callback)(int, int))
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_depth && irq == 15);
    if (compat_vm_test_eoi) return FALSE;
    compat_vm_test_eoi = callback;
    return TRUE;
}

static BOOL compat_vm_test_remove_eoi(int irq, void (*callback)(int, int))
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_depth && irq == 15);
    if (callback != compat_vm_test_eoi) return FALSE;
    compat_vm_test_eoi = NULL;
    return TRUE;
}

static void compat_vm_test_raise_irq(ULONG adapter, ULONG line, LONG count)
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_depth && compat_vm_test_owner && adapter == 1 && line == 7 && count == 1);
    ++compat_vm_test_raises;
}

static void compat_vm_test_cancel_irq(ULONG adapter, ULONG line)
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_depth && adapter == 1 && line == 7 && compat_vm_test_eoi);
    ++compat_vm_test_cancels;
    compat_vm_test_eoi(15, -1);
}

const compat_guest_memory_cpu_access *compat_guest_memory_cpu_access_current(void)
{
    static const compat_guest_memory_cpu_access access = {
        .ica_lock = compat_vm_test_lock, .ica_unlock = compat_vm_test_unlock, .reserve_irq = compat_vm_test_reserve,
        .release_irq = compat_vm_test_release, .register_eoi = compat_vm_test_register_eoi, .remove_eoi = compat_vm_test_remove_eoi,
        .raise_interrupt = compat_vm_test_raise_irq, .cancel_interrupt = compat_vm_test_cancel_irq
    };
    return &access;
}

static DWORD compat_vm_test_post(uint64_t *serial)
{
    DWORD error;
    compat_vm_test_lock();
    error = compat_vm_notification_post();
    *serial = 0;
    if (!error) error = compat_vm_notification_snapshot(serial);
    compat_vm_test_unlock();
    return error;
}

int main(void)
{
    WORD irq;
    uint64_t first, second, latest;
    COMPAT_VM_TEST_CHECK(compat_vm_test_post(&first) == ERROR_NOT_READY && !first);
    compat_vm_test_busy = 1;
    COMPAT_VM_TEST_CHECK(compat_vm_notification_open(&irq) == ERROR_BUSY && irq == 0xffff);
    compat_vm_test_busy = 0;
    compat_vm_test_eoi = compat_vm_test_occupied;
    COMPAT_VM_TEST_CHECK(compat_vm_notification_open(&irq) == ERROR_BUSY && !compat_vm_test_owner);
    compat_vm_test_eoi = NULL;
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_open(&irq) && irq == 15);
    COMPAT_VM_TEST_CHECK(compat_vm_notification_open(&irq) == ERROR_ALREADY_EXISTS);
    COMPAT_VM_TEST_CHECK(!compat_vm_test_post(&first) && compat_vm_test_raises == 0);
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_ready() && compat_vm_test_raises == 1);
    COMPAT_VM_TEST_CHECK(!compat_vm_test_post(&second) && second > first && compat_vm_test_raises == 1);
    compat_vm_test_eoi(15, -1);
    COMPAT_VM_TEST_CHECK(compat_vm_test_raises == 2); /* reset must not lose unacknowledged work */
    compat_vm_test_lock();
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_snapshot(&latest) && latest == second);
    compat_vm_test_unlock();
    COMPAT_VM_TEST_CHECK(compat_vm_notification_acknowledge(second + 1) == ERROR_INVALID_DATA);
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_acknowledge(first));
    compat_vm_test_eoi(15, 0);
    COMPAT_VM_TEST_CHECK(compat_vm_test_raises == 3); /* old ack cannot consume the newer post */
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_acknowledge(second));
    compat_vm_test_eoi(15, 0);
    COMPAT_VM_TEST_CHECK(compat_vm_test_raises == 3);
    COMPAT_VM_TEST_CHECK(compat_vm_notification_acknowledge(first) == ERROR_INVALID_DATA);
    COMPAT_VM_TEST_CHECK(!compat_vm_test_post(&latest) && compat_vm_test_raises == 4);
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_close() && compat_vm_test_raises == 4 && compat_vm_test_cancels == 1);
    COMPAT_VM_TEST_CHECK(!compat_vm_test_owner && !compat_vm_test_eoi);
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_close() && compat_vm_test_cancels == 1);
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_open(&irq));
    COMPAT_VM_TEST_CHECK(compat_vm_notification_acknowledge(first) == ERROR_INVALID_DATA);
    COMPAT_VM_TEST_CHECK(!compat_vm_test_post(&second) && second > latest);
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_close());
    COMPAT_VM_TEST_CHECK(!compat_vm_test_owner && !compat_vm_test_eoi && !compat_vm_test_depth);
    /* EOI slot and IRQ reservation have independent ownership checks. */
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_open(&irq));
    compat_vm_test_eoi = compat_vm_test_occupied;
    COMPAT_VM_TEST_CHECK(compat_vm_notification_close() == ERROR_INVALID_STATE);
    COMPAT_VM_TEST_CHECK(!compat_vm_test_owner && compat_vm_test_eoi == compat_vm_test_occupied);
    compat_vm_test_eoi = NULL;
    COMPAT_VM_TEST_CHECK(!compat_vm_notification_open(&irq));
    compat_vm_test_owner = &irq;
    COMPAT_VM_TEST_CHECK(compat_vm_notification_close() == ERROR_INVALID_STATE);
    COMPAT_VM_TEST_CHECK(compat_vm_test_owner == &irq && !compat_vm_test_eoi && !compat_vm_test_depth);
    return 0;
}
