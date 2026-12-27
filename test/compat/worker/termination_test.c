#include <stdio.h>
#include <stdlib.h>
#include "compat/worker/termination.c"

static unsigned compat_worker_test_stop_calls;
static uint32_t compat_worker_test_stop_code;
static void compat_worker_test_close(void)
{
    ++compat_worker_test_stop_calls;
}
int compat_worker_host_escape_terminate_current(uint32_t code)
{
    if (!compat_worker_test_stop_calls) abort(); /* Original close must precede escape, even unbound. */
    compat_worker_test_stop_code = code;
    return 0;
}

int compat_host_context_active(const compat_host_context *host)
{
    if (host) abort();
    return 0;
}

compat_host_context *__cdecl compat_host_context_current(void)
{
    return NULL;
}
static LONG compat_worker_test_assertions;
#define COMPAT_WORKER_TEST_CHECK(x) do { InterlockedIncrement(&compat_worker_test_assertions); if (!(x)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static void compat_worker_test_other_shutdown(void) { abort(); }

int main(void)
{
    COMPAT_WORKER_TEST_CHECK(!compat_worker_termination_bind(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    COMPAT_WORKER_TEST_CHECK(compat_worker_termination_bind(compat_worker_test_close));
    COMPAT_WORKER_TEST_CHECK(compat_worker_termination_bind(compat_worker_test_close));
    COMPAT_WORKER_TEST_CHECK(!compat_worker_termination_bind(compat_worker_test_other_shutdown) &&
        GetLastError()==ERROR_ALREADY_INITIALIZED);
    SetLastError(ERROR_SUCCESS);
    ClearInstanceDataMarking();
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_stop_calls == 1 && compat_worker_test_stop_code == ERROR_CALL_NOT_IMPLEMENTED);
    COMPAT_WORKER_TEST_CHECK(GetLastError() == ERROR_CALL_NOT_IMPLEMENTED);
    printf("PASS %ld termination assertions\n", compat_worker_test_assertions);
    return 0;
}
