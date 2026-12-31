#include "compat/include/host_context.h"
#undef NDEBUG
#include <assert.h>
#include <string.h>

static compat_host_context compat_worker_test_owner;
static unsigned compat_worker_test_trace, compat_worker_test_refuse;

static void compat_worker_test_record(void *arg)
{
    compat_worker_test_trace = compat_worker_test_trace * 10 + *(unsigned *)arg;
}

static int compat_worker_test_bind(void *arg)
{
    assert(compat_host_context_current() == &compat_worker_test_owner);
    compat_worker_test_record(arg);
    return *(unsigned *)arg != compat_worker_test_refuse;
}

static int compat_worker_test_unbind(void *arg)
{
    assert(compat_worker_host_thread_is_finishing() == !compat_worker_test_refuse);
    compat_worker_test_record(arg);
    return 1;
}

static void compat_worker_test_hooks(compat_host_context *host)
{
    static unsigned first = 1, second = 2;
    assert(compat_worker_host_thread_register(host, compat_worker_test_bind, compat_worker_test_unbind, &first));
    assert(compat_worker_host_thread_register(host, compat_worker_test_bind, compat_worker_test_unbind, &second));
    compat_worker_test_refuse = second;
    assert(!COMPAT_WORKER_HOST_CONTEXT_BIND(host));
    assert(compat_worker_test_trace == 121 && !compat_host_context_current() && !compat_worker_host_thread_count(host));
    assert(!compat_worker_host_thread_unregister(host, compat_worker_test_bind, compat_worker_test_unbind, &first));
    assert(compat_worker_host_thread_unregister(host, compat_worker_test_bind, compat_worker_test_unbind, &second));
    compat_worker_test_trace = 0;
    assert(COMPAT_WORKER_HOST_CONTEXT_BIND(host));
    assert(!compat_worker_host_thread_register(host, compat_worker_test_bind, compat_worker_test_unbind, &second));
    compat_worker_test_refuse = 0;
    assert(compat_worker_host_thread_register(host, compat_worker_test_bind, compat_worker_test_unbind, &second));
    assert(compat_worker_host_thread_finish(host) && !compat_worker_host_thread_is_finishing());
    assert(compat_worker_test_trace == 12221 && !compat_worker_host_thread_count(host));
    assert(compat_worker_host_thread_unregister(host, compat_worker_test_bind, compat_worker_test_unbind, &second));
    assert(compat_worker_host_thread_unregister(host, compat_worker_test_bind, compat_worker_test_unbind, &first));
}

static void compat_worker_test_escape(compat_host_context *host)
{
    static uint32_t status;
    jmp_buf env;
    assert(COMPAT_WORKER_HOST_CONTEXT_BIND(host));
    if (!setjmp(env)) {
        assert(compat_worker_host_escape_arm(host, &env, &status));
        assert(!compat_worker_host_escape_arm(host, &env, &status));
        assert(!compat_worker_host_thread_unbind(host));
        compat_worker_host_escape_terminate_current(23);
        assert(0);
    }
    assert(status == 23 && host->state == COMPAT_WORKER_HOST_CONTEXT_COMPLETED);
    compat_worker_host_escape_disarm(host);
    assert(!host->escape_stack && compat_worker_host_thread_unbind(host));
}

static void compat_worker_test_snapshot(compat_host_context *host)
{
    uint32_t w, h, bytes;
    uint8_t *data, copy[4] = {0};
    assert(compat_worker_host_text_acquire_writable(host, 2, 1, 2, &data));
    memcpy(data, "A B ", 4);
    assert(!compat_worker_host_text_acquire_writable(host, UINT32_MAX, 2, 2, &data));
    assert(!compat_worker_host_text_snapshot(host, copy, 3, NULL, NULL, NULL) && !copy[0]);
    assert(compat_worker_host_text_acquire_writable(host, 1, 2, 2, &data));
    assert(compat_worker_host_text_snapshot(host, copy, 4, &w, &h, &bytes));
    assert(w == 1 && h == 2 && bytes == 4 && !memcmp(copy, "A B ", 4));
}

int main(void)
{
    compat_host_context *host = &compat_worker_test_owner;
    unsigned first = 3, second = 4;
    host->threads.count = -1;
    assert(!compat_worker_host_context_valid(host));
    host->threads.count = 0;
    host->state = COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
    compat_worker_test_hooks(host);
    compat_worker_test_snapshot(host);
    assert(compat_worker_host_context_register(host, compat_worker_test_record, &first));
    assert(compat_worker_host_context_register(host, compat_worker_test_record, &second));
    assert(compat_worker_host_context_register(host, compat_worker_test_record, &first));
    compat_worker_test_escape(host);
    compat_worker_test_trace = 0;
    compat_worker_host_context_dispose(host);
    assert(compat_worker_test_trace == 43 && !host->cleanup_count);
    assert(!host->presentation_text_storage && !compat_worker_host_text_describe(host, NULL, NULL, NULL));
    return 0;
}
