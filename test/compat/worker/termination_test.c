#include <stdio.h>
#include <stdlib.h>
#include "compat/worker/termination.c"

static unsigned compat_worker_test_stop_calls;
static compat_host_context compat_worker_test_host;
static int compat_worker_test_active;
static unsigned compat_worker_test_escapes, compat_worker_test_closed_at_escape;
static uint32_t compat_worker_test_stop_code;
static void compat_worker_test_close(void)
{
    ++compat_worker_test_stop_calls;
}
int compat_worker_host_escape_terminate_current(uint32_t code)
{
    ++compat_worker_test_escapes;
    compat_worker_test_closed_at_escape = compat_worker_test_stop_calls;
    compat_worker_test_stop_code = code;
    return compat_worker_test_active;
}

int compat_host_context_active(const compat_host_context *host)
{
    if (host != compat_host_context_current()) abort();
    return compat_worker_test_active;
}

compat_host_context *__cdecl compat_host_context_current(void)
{
    return compat_worker_test_active ? &compat_worker_test_host : NULL;
}
static unsigned compat_worker_test_assertions;
#define COMPAT_WORKER_TEST_CHECK(x) do { ++compat_worker_test_assertions; if (!(x)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static void compat_worker_test_other_shutdown(void) { abort(); }

int main(void)
{
    COMPAT_WORKER_TEST_CHECK(!compat_worker_termination_bind(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    COMPAT_WORKER_TEST_CHECK(compat_worker_termination_bind(compat_worker_test_close));
    COMPAT_WORKER_TEST_CHECK(compat_worker_termination_bind(compat_worker_test_close));
    COMPAT_WORKER_TEST_CHECK(!compat_worker_termination_bind(compat_worker_test_other_shutdown) &&
        GetLastError()==ERROR_ALREADY_INITIALIZED);
    COMPAT_WORKER_TEST_CHECK(!mvdm_softpc_terminate_current_session(1, 17));
    COMPAT_WORKER_TEST_CHECK(!compat_worker_test_escapes && !compat_worker_test_stop_calls);
    compat_worker_test_active = 1;
    COMPAT_WORKER_TEST_CHECK(mvdm_softpc_terminate_current_session(0, 23));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_escapes == 1 && compat_worker_test_stop_code == 23 &&
        !compat_worker_test_stop_calls);
    COMPAT_WORKER_TEST_CHECK(mvdm_softpc_terminate_current_session(1, 31));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_escapes == 2 && compat_worker_test_stop_code == 31 &&
        compat_worker_test_closed_at_escape == 1 && compat_worker_test_stop_calls == 1);
    compat_worker_test_active = 0;
    SetLastError(ERROR_SUCCESS);
    ClearInstanceDataMarking();
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_escapes == 3 && compat_worker_test_closed_at_escape == 2 &&
        compat_worker_test_stop_calls == 2 && compat_worker_test_stop_code == ERROR_CALL_NOT_IMPLEMENTED);
    COMPAT_WORKER_TEST_CHECK(GetLastError() == ERROR_CALL_NOT_IMPLEMENTED);
    printf("PASS %u termination assertions\n", compat_worker_test_assertions);
    return 0;
}
