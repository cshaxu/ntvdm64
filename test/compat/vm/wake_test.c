#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/vm/mvdm_vm_notification_interface.h"
#include "compat/vm/mvdm_vm_wake_interface.h"
#include <stdio.h>
#include <stdlib.h>

#define COMPAT_VM_TEST_CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "%d: %s\n", __LINE__, #condition); exit(1); \
} } while (0)

static int compat_vm_test_lock_depth;
static int compat_vm_test_ready;
static uint64_t compat_vm_test_published;

static void compat_vm_test_lock(void) { COMPAT_VM_TEST_CHECK(compat_vm_test_lock_depth == 0); ++compat_vm_test_lock_depth; }
static void compat_vm_test_unlock(void) { COMPAT_VM_TEST_CHECK(compat_vm_test_lock_depth == 1); --compat_vm_test_lock_depth; }

const compat_guest_memory_cpu_access *compat_guest_memory_cpu_access_current(void)
{
    static const compat_guest_memory_cpu_access access = {.ica_lock = compat_vm_test_lock, .ica_unlock = compat_vm_test_unlock};
    return &access;
}

DWORD compat_vm_notification_snapshot(uint64_t *serial)
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_lock_depth == 1);
    if (serial) *serial = compat_vm_test_published;
    return compat_vm_test_ready ? ERROR_SUCCESS : ERROR_NOT_READY;
}

DWORD compat_vm_notification_post(void)
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_lock_depth == 1);
    if (!compat_vm_test_ready) return ERROR_NOT_READY;
    ++compat_vm_test_published;
    return ERROR_SUCCESS;
}

static DWORD compat_vm_test_publish(uint32_t vm, uint64_t generation, uint64_t *serial)
{
    DWORD error;
    compat_vm_test_lock();
    error = compat_vm_wake_publish(vm, generation);
    *serial = error ? 0 : compat_vm_test_published;
    compat_vm_test_unlock();
    return error;
}

typedef struct compat_vm_test_producer_context {
    HANDLE published, resume;
    DWORD first_error, retired_error, reused_error;
} compat_vm_test_producer_context;
static DWORD WINAPI compat_vm_test_publish_from_host(void *argument)
{
    compat_vm_test_producer_context *p = argument;
    uint64_t serial;
    p->first_error = compat_vm_test_publish(3, 30, &serial);
    SetEvent(p->published);
    if (WaitForSingleObject(p->resume, INFINITE) != WAIT_OBJECT_0)
        return ERROR_INVALID_HANDLE;
    p->retired_error = compat_vm_test_publish(3, 30, &serial);
    p->reused_error = compat_vm_test_publish(3, 31, &serial);
    return ERROR_SUCCESS;
}

static void compat_vm_test_check_publish_after_reuse(void)
{
    compat_vm_test_producer_context producer = {0};
    compat_vm_wake_identity wake;
    HANDLE thread;
    DWORD thread_result;
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(3, 30));
    producer.published = CreateEventW(NULL, FALSE, FALSE, NULL);
    producer.resume = CreateEventW(NULL, FALSE, FALSE, NULL);
    COMPAT_VM_TEST_CHECK(producer.published && producer.resume);
    thread = CreateThread(NULL, 0, compat_vm_test_publish_from_host, &producer, 0, NULL);
    COMPAT_VM_TEST_CHECK(thread != NULL);
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(producer.published, 5000) == WAIT_OBJECT_0);
    COMPAT_VM_TEST_CHECK(!producer.first_error);
    /* Retire with an unread completion, then reuse the same VM handle.
     * The old producer must not publish into the new generation. */
    compat_console_io_input key = {.type = KEY_EVENT}, observed;
    key.event.key.character = 'A';
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_return_input(3, 30, &key, 1));
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_retire(3, 30));
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(3, 31));
    COMPAT_VM_TEST_CHECK(compat_vm_wake_return_input(3, 30, &key, 1) == ERROR_NOT_FOUND);
    key.event.key.character = 'B';
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_return_input(3, 31, &key, 1));
    compat_vm_test_lock();
    COMPAT_VM_TEST_CHECK(compat_vm_wake_read_input(3, 30, &observed, TRUE) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_read_input(3, 31, &observed, TRUE) && observed.event.key.character == 'B');
    COMPAT_VM_TEST_CHECK(compat_vm_wake_read_input(3, 31, &observed, TRUE) == ERROR_NO_MORE_ITEMS);
    compat_vm_test_unlock();
    COMPAT_VM_TEST_CHECK(SetEvent(producer.resume));
    COMPAT_VM_TEST_CHECK(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
    COMPAT_VM_TEST_CHECK(GetExitCodeThread(thread, &thread_result) && !thread_result);
    COMPAT_VM_TEST_CHECK(producer.retired_error == ERROR_NOT_FOUND && !producer.reused_error);
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_take(&wake) && wake.vm == 3 && wake.generation == 31);
    COMPAT_VM_TEST_CHECK(compat_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    CloseHandle(thread);
    CloseHandle(producer.resume);
    CloseHandle(producer.published);
}

int main(void)
{
    uint64_t first, second, latest;
    compat_vm_wake_identity wake;

    COMPAT_VM_TEST_CHECK(compat_vm_wake_register(1, 1) == ERROR_NOT_READY);
    compat_vm_test_ready = 1;
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(1, 11));
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(2, 12));
    compat_vm_test_lock();
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_generation(1, &latest) && latest == 11);
    COMPAT_VM_TEST_CHECK(compat_vm_wake_generation(3, &latest) == ERROR_NOT_FOUND);
    compat_vm_test_unlock();
    COMPAT_VM_TEST_CHECK(compat_vm_wake_register(1, 99) == ERROR_ALREADY_EXISTS);
    COMPAT_VM_TEST_CHECK(compat_vm_test_publish(1, 99, &latest) == ERROR_NOT_FOUND && !latest);
    COMPAT_VM_TEST_CHECK(!compat_vm_test_publish(1, 11, &first));
    COMPAT_VM_TEST_CHECK(!compat_vm_test_publish(2, 12, &second) && second > first);
    COMPAT_VM_TEST_CHECK(!compat_vm_test_publish(1, 11, &latest) && latest > second);
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_take(&wake) && wake.vm == 1 && wake.generation == 11);
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_retire(1, 11));
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_take(&wake) && wake.vm == 2 && wake.generation == 12);
    COMPAT_VM_TEST_CHECK(compat_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    COMPAT_VM_TEST_CHECK(!compat_vm_test_publish(2, 12, &latest));
    COMPAT_VM_TEST_CHECK(compat_vm_wake_retire(2, 11) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_take(&wake) && wake.vm == 2);
    COMPAT_VM_TEST_CHECK(!compat_vm_wake_register(1, 22));
    COMPAT_VM_TEST_CHECK(compat_vm_test_publish(1, 11, &latest) == ERROR_NOT_FOUND);
    compat_vm_test_ready = 0;
    COMPAT_VM_TEST_CHECK(compat_vm_test_publish(1, 22, &latest) == ERROR_NOT_READY && !latest);
    COMPAT_VM_TEST_CHECK(compat_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    compat_vm_test_ready = 1;
    COMPAT_VM_TEST_CHECK(!compat_vm_test_publish(1, 22, &latest));
    compat_vm_wake_reset();
    COMPAT_VM_TEST_CHECK(compat_vm_wake_take(&wake) == ERROR_NO_MORE_ITEMS);
    COMPAT_VM_TEST_CHECK(compat_vm_wake_retire(1, 22) == ERROR_NOT_FOUND);
    compat_vm_test_check_publish_after_reuse();
    COMPAT_VM_TEST_CHECK(!compat_vm_test_lock_depth);
    return 0;
}
