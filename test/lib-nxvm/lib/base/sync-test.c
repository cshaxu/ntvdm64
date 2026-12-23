#include "lib/base/sync_interface.h"
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); return 1; } \
} while (0)

typedef struct {
    base_sync_event *started;
    base_sync_wait_result result;
} task_state;

static void wait_for_cancel(void *opaque, const base_sync_task *task)
{
    task_state *state = opaque;
    if (base_sync_event_signal(state->started) == LIB_STATUS_OK)
        state->result = base_sync_wait_any(LIB_NULL, 0, task, 5000, LIB_NULL);
}

int main(void)
{
    base_sync_event *manual, *automatic, *events[2] = {0};
    base_sync_mutex *mutex;
    base_sync_task *task;
    task_state state;
    lib_u32 index;
    /* The provider requires writable slots, live events and a valid task entry. */
    manual = (base_sync_event *)&manual;
    CHECK(base_sync_event_create((base_sync_event_mode)99, &manual) == LIB_STATUS_INVALID_ARGUMENT && !manual);
    CHECK(base_sync_event_wait(manual, 0) == BASE_SYNC_WAIT_INVALID_ARGUMENT);
    CHECK(base_sync_wait_any(LIB_NULL, 1, LIB_NULL, 0, &index) == BASE_SYNC_WAIT_INVALID_ARGUMENT);
    CHECK(base_sync_wait_any(LIB_NULL, 0, LIB_NULL, 0, &index) == BASE_SYNC_WAIT_INVALID_ARGUMENT);
    CHECK(base_sync_wait_any(events, 64, LIB_NULL, 0, &index) == BASE_SYNC_WAIT_INVALID_ARGUMENT);
    CHECK(base_sync_mutex_create(&mutex) == LIB_STATUS_OK);
    base_sync_mutex_lock(mutex);
    base_sync_mutex_unlock(mutex);
    base_sync_mutex_destroy(mutex);

    CHECK(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &manual) == LIB_STATUS_OK);
    CHECK(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &automatic) == LIB_STATUS_OK);
    events[0] = manual;
    events[1] = automatic;
    CHECK(base_sync_wait_any(events, 2, LIB_NULL, 0, &index) == BASE_SYNC_WAIT_TIMED_OUT);
    CHECK(index == LIB_UINT32_MAX);
    CHECK(base_sync_event_signal(automatic) == LIB_STATUS_OK);
    CHECK(base_sync_wait_any(events, 2, LIB_NULL, 0, &index) == BASE_SYNC_WAIT_SIGNALED && index == 1);
    CHECK(base_sync_event_wait(automatic, 0) == BASE_SYNC_WAIT_TIMED_OUT);
    CHECK(base_sync_event_signal(automatic) == LIB_STATUS_OK);
    CHECK(base_sync_event_signal(manual) == LIB_STATUS_OK);
    CHECK(base_sync_wait_any(events, 2, LIB_NULL, 0, &index) == BASE_SYNC_WAIT_SIGNALED && index == 0);
    CHECK(base_sync_event_wait(manual, 0) == BASE_SYNC_WAIT_SIGNALED);
    CHECK(base_sync_event_reset(manual) == LIB_STATUS_OK);
    CHECK(base_sync_event_wait(manual, 0) == BASE_SYNC_WAIT_TIMED_OUT);

    state.started = manual;
    state.result = BASE_SYNC_WAIT_FAULT;
    CHECK(base_sync_task_create(wait_for_cancel, &state, &task) == LIB_STATUS_OK);
    CHECK(base_sync_event_wait(manual, 5000) == BASE_SYNC_WAIT_SIGNALED);
    CHECK(!base_sync_task_cancelled(task));
    CHECK(base_sync_wait_any(events, 2, task, 0, &index) == BASE_SYNC_WAIT_SIGNALED && index == 0);
    CHECK(base_sync_task_request_cancel(task) == LIB_STATUS_OK);
    CHECK(base_sync_task_cancelled(task));
    CHECK(base_sync_wait_any(events, 2, task, 0, &index) == BASE_SYNC_WAIT_CANCELLED);
    CHECK(index == LIB_UINT32_MAX);
    CHECK(base_sync_task_join(task) == LIB_STATUS_OK && state.result == BASE_SYNC_WAIT_CANCELLED);
    CHECK(base_sync_task_destroy(task) == LIB_STATUS_OK);
    base_sync_event_destroy(automatic);
    base_sync_event_destroy(manual);
    puts("PASS SoftPC event reset modes, wait order and task cancellation");
    return 0;
}
