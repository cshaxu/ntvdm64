#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/mvdm_vm_notification.h"
#include "compat/include/mvdm_vm_wake.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "%d: %s\n", __LINE__, #condition); exit(1); \
} } while (0)

static int lock_depth;
static int ready;
static uint64_t published;

static void lock(void) { CHECK(lock_depth == 0); ++lock_depth; }
static void unlock(void) { CHECK(lock_depth == 1); --lock_depth; }

const mvdm_cpu_access *mvdm_cpu_access_current(void)
{
    static const mvdm_cpu_access access = {.ica_lock = lock, .ica_unlock = unlock};
    return &access;
}

DWORD mvdm_vm_notification_snapshot(uint64_t *serial)
{
    CHECK(lock_depth == 1);
    *serial = published;
    return ready ? ERROR_SUCCESS : ERROR_NOT_READY;
}

DWORD mvdm_vm_notification_post(uint64_t *serial)
{
    CHECK(lock_depth == 1);
    if (!ready) return ERROR_NOT_READY;
    *serial = ++published;
    return ERROR_SUCCESS;
}

int main(void)
{
    uint64_t first, second, latest;
    mvdm_vm_wake_identity wake;

    CHECK(mvdm_vm_wake_register(1, 1) == ERROR_NOT_READY);
    ready = 1;
    CHECK(!mvdm_vm_wake_register(1, 11));
    CHECK(!mvdm_vm_wake_register(2, 12));
    CHECK(mvdm_vm_wake_register(1, 99) == ERROR_ALREADY_EXISTS);
    CHECK(mvdm_vm_wake_publish(1, 99, &latest) == ERROR_NOT_FOUND && !latest);
    CHECK(!mvdm_vm_wake_publish(1, 11, &first));
    CHECK(!mvdm_vm_wake_publish(2, 12, &second) && second > first);
    CHECK(!mvdm_vm_wake_publish(1, 11, &latest) && latest > second);
    CHECK(!mvdm_vm_wake_take(&wake) && wake.vm == 1 && wake.generation == 11);
    CHECK(!mvdm_vm_wake_retire(1, 11));
    CHECK(!mvdm_vm_wake_take(&wake) && wake.vm == 2 && wake.generation == 12);
    CHECK(mvdm_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    CHECK(!mvdm_vm_wake_publish(2, 12, &latest));
    CHECK(mvdm_vm_wake_retire(2, 11) == ERROR_NOT_FOUND);
    CHECK(!mvdm_vm_wake_take(&wake) && wake.vm == 2);
    CHECK(!mvdm_vm_wake_register(1, 22));
    CHECK(mvdm_vm_wake_publish(1, 11, &latest) == ERROR_NOT_FOUND);
    ready = 0;
    CHECK(mvdm_vm_wake_publish(1, 22, &latest) == ERROR_NOT_READY && !latest);
    CHECK(mvdm_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    ready = 1;
    CHECK(!mvdm_vm_wake_publish(1, 22, &latest));
    mvdm_vm_wake_reset();
    CHECK(mvdm_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    CHECK(mvdm_vm_wake_retire(1, 22) == ERROR_NOT_FOUND);
    CHECK(!lock_depth);
    return 0;
}
