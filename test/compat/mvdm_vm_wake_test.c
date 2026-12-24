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
    if (serial) *serial = published;
    return ready ? ERROR_SUCCESS : ERROR_NOT_READY;
}

DWORD mvdm_vm_notification_post(void)
{
    CHECK(lock_depth == 1);
    if (!ready) return ERROR_NOT_READY;
    ++published;
    return ERROR_SUCCESS;
}

static DWORD publish(uint32_t vm, uint64_t generation, uint64_t *serial)
{
    DWORD error;
    lock();
    error = mvdm_vm_wake_publish(vm, generation);
    *serial = error ? 0 : published;
    unlock();
    return error;
}

typedef struct producer_context {
    HANDLE published, resume;
    DWORD first_error, retired_error, reused_error;
} producer_context;
static DWORD WINAPI publish_from_host(void *argument)
{
    producer_context *p = argument;
    uint64_t serial;
    p->first_error = publish(3, 30, &serial);
    SetEvent(p->published);
    if (WaitForSingleObject(p->resume, INFINITE) != WAIT_OBJECT_0)
        return ERROR_INVALID_HANDLE;
    p->retired_error = publish(3, 30, &serial);
    p->reused_error = publish(3, 31, &serial);
    return ERROR_SUCCESS;
}

static void check_publish_after_reuse(void)
{
    producer_context producer = {0};
    mvdm_vm_wake_identity wake;
    HANDLE thread;
    DWORD thread_result;
    CHECK(!mvdm_vm_wake_register(3, 30));
    producer.published = CreateEventW(NULL, FALSE, FALSE, NULL);
    producer.resume = CreateEventW(NULL, FALSE, FALSE, NULL);
    CHECK(producer.published && producer.resume);
    thread = CreateThread(NULL, 0, publish_from_host, &producer, 0, NULL);
    CHECK(thread != NULL);
    CHECK(WaitForSingleObject(producer.published, 5000) == WAIT_OBJECT_0);
    CHECK(!producer.first_error);
    /* Retire with an unread completion, then reuse the same VM handle.
     * The old producer must not publish into the new generation. */
    console_io_input key = {.type = KEY_EVENT}, observed;
    key.event.key.character = 'A';
    CHECK(!mvdm_vm_wake_return_input(3, 30, &key, 1));
    CHECK(!mvdm_vm_wake_retire(3, 30));
    CHECK(!mvdm_vm_wake_register(3, 31));
    CHECK(mvdm_vm_wake_return_input(3, 30, &key, 1) == ERROR_NOT_FOUND);
    key.event.key.character = 'B';
    CHECK(!mvdm_vm_wake_return_input(3, 31, &key, 1));
    lock();
    CHECK(mvdm_vm_wake_read_input(3, 30, &observed, TRUE) == ERROR_NOT_FOUND);
    CHECK(!mvdm_vm_wake_read_input(3, 31, &observed, TRUE) && observed.event.key.character == 'B');
    CHECK(mvdm_vm_wake_read_input(3, 31, &observed, TRUE) == ERROR_NO_MORE_ITEMS);
    unlock();
    CHECK(SetEvent(producer.resume));
    CHECK(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(thread, &thread_result) && !thread_result);
    CHECK(producer.retired_error == ERROR_NOT_FOUND && !producer.reused_error);
    CHECK(!mvdm_vm_wake_take(&wake) && wake.vm == 3 && wake.generation == 31);
    CHECK(mvdm_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    CloseHandle(thread);
    CloseHandle(producer.resume);
    CloseHandle(producer.published);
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
    CHECK(publish(1, 99, &latest) == ERROR_NOT_FOUND && !latest);
    CHECK(!publish(1, 11, &first));
    CHECK(!publish(2, 12, &second) && second > first);
    CHECK(!publish(1, 11, &latest) && latest > second);
    CHECK(!mvdm_vm_wake_take(&wake) && wake.vm == 1 && wake.generation == 11);
    CHECK(!mvdm_vm_wake_retire(1, 11));
    CHECK(!mvdm_vm_wake_take(&wake) && wake.vm == 2 && wake.generation == 12);
    CHECK(mvdm_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    CHECK(!publish(2, 12, &latest));
    CHECK(mvdm_vm_wake_retire(2, 11) == ERROR_NOT_FOUND);
    CHECK(!mvdm_vm_wake_take(&wake) && wake.vm == 2);
    CHECK(!mvdm_vm_wake_register(1, 22));
    CHECK(publish(1, 11, &latest) == ERROR_NOT_FOUND);
    ready = 0;
    CHECK(publish(1, 22, &latest) == ERROR_NOT_READY && !latest);
    CHECK(mvdm_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    ready = 1;
    CHECK(!publish(1, 22, &latest));
    mvdm_vm_wake_reset();
    CHECK(mvdm_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    CHECK(mvdm_vm_wake_retire(1, 22) == ERROR_NOT_FOUND);
    check_publish_after_reuse();
    CHECK(!lock_depth);
    return 0;
}
