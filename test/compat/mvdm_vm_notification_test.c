#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/mvdm_vm_notification.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static void (*eoi)(int, int);
static HANDLE owner;
static int depth, raises, cancels, busy;

static void lock(void) { ++depth; }
static void unlock(void) { CHECK(depth > 0); --depth; }
static void occupied(int irq, int count) { (void)irq; (void)count; }

static WORD reserve(HANDLE handle, WORD irq)
{
    CHECK(depth && irq == 0xffff && handle);
    if (busy || owner) return 0xffff;
    owner = handle;
    return 15;
}

static BOOL release(HANDLE handle, WORD irq)
{
    CHECK(depth && irq == 15);
    if (handle != owner) return FALSE;
    owner = NULL;
    return TRUE;
}

static BOOL register_eoi(int irq, void (*callback)(int, int))
{
    CHECK(depth && irq == 15);
    if (eoi) return FALSE;
    eoi = callback;
    return TRUE;
}

static BOOL remove_eoi(int irq, void (*callback)(int, int))
{
    CHECK(depth && irq == 15);
    if (callback != eoi) return FALSE;
    eoi = NULL;
    return TRUE;
}

static void raise_irq(ULONG adapter, ULONG line, LONG count)
{
    CHECK(depth && owner && adapter == 1 && line == 7 && count == 1);
    ++raises;
}

static void cancel_irq(ULONG adapter, ULONG line)
{
    CHECK(depth && adapter == 1 && line == 7 && eoi);
    ++cancels;
    eoi(15, -1);
}

const mvdm_cpu_access *mvdm_cpu_access_current(void)
{
    static const mvdm_cpu_access access = {
        .ica_lock = lock, .ica_unlock = unlock, .reserve_irq = reserve,
        .release_irq = release, .register_eoi = register_eoi, .remove_eoi = remove_eoi,
        .raise_interrupt = raise_irq, .cancel_interrupt = cancel_irq
    };
    return &access;
}

static DWORD post(uint64_t *serial)
{
    DWORD error;
    lock();
    error = mvdm_vm_notification_post();
    *serial = 0;
    if (!error) error = mvdm_vm_notification_snapshot(serial);
    unlock();
    return error;
}

int main(void)
{
    WORD irq;
    uint64_t first, second, latest;
    CHECK(post(&first) == ERROR_NOT_READY && !first);
    busy = 1;
    CHECK(mvdm_vm_notification_open(&irq) == ERROR_BUSY && irq == 0xffff);
    busy = 0;
    eoi = occupied;
    CHECK(mvdm_vm_notification_open(&irq) == ERROR_BUSY && !owner);
    eoi = NULL;
    CHECK(!mvdm_vm_notification_open(&irq) && irq == 15);
    CHECK(mvdm_vm_notification_open(&irq) == ERROR_ALREADY_EXISTS);
    CHECK(!post(&first) && raises == 0);
    CHECK(!mvdm_vm_notification_ready() && raises == 1);
    CHECK(!post(&second) && second > first && raises == 1);
    eoi(15, -1);
    CHECK(raises == 2); /* reset must not lose unacknowledged work */
    lock();
    CHECK(!mvdm_vm_notification_snapshot(&latest) && latest == second);
    unlock();
    CHECK(mvdm_vm_notification_acknowledge(second + 1) == ERROR_INVALID_DATA);
    CHECK(!mvdm_vm_notification_acknowledge(first));
    eoi(15, 0);
    CHECK(raises == 3); /* old ack cannot consume the newer post */
    CHECK(!mvdm_vm_notification_acknowledge(second));
    eoi(15, 0);
    CHECK(raises == 3);
    CHECK(mvdm_vm_notification_acknowledge(first) == ERROR_INVALID_DATA);
    CHECK(!post(&latest) && raises == 4);
    CHECK(!mvdm_vm_notification_close() && raises == 4 && cancels == 1);
    CHECK(!owner && !eoi);
    CHECK(!mvdm_vm_notification_close() && cancels == 1);
    CHECK(!mvdm_vm_notification_open(&irq));
    CHECK(mvdm_vm_notification_acknowledge(first) == ERROR_INVALID_DATA);
    CHECK(!post(&second) && second > latest);
    CHECK(!mvdm_vm_notification_close());
    CHECK(!owner && !eoi && !depth);
    /* EOI slot and IRQ reservation have independent ownership checks. */
    CHECK(!mvdm_vm_notification_open(&irq));
    eoi = occupied;
    CHECK(mvdm_vm_notification_close() == ERROR_INVALID_STATE);
    CHECK(!owner && eoi == occupied);
    eoi = NULL;
    CHECK(!mvdm_vm_notification_open(&irq));
    owner = &irq;
    CHECK(mvdm_vm_notification_close() == ERROR_INVALID_STATE);
    CHECK(owner == &irq && !eoi && !depth);
    return 0;
}
