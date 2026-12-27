#include "mvdm_vm_executor.h"
#include "compat/vm/mvdm_vm_continuation_store_interface.h"
#include "compat/vm/mvdm_vm_notification_interface.h"
#include "compat/console/console_endpoint_interface.h"
#include "compat/vm/mvdm_vm_wake_interface.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../compat/vm/vm_fixture.h"

static LONG ntvdm_exe_test_assertions;
#define NTVDM_EXE_TEST_CHECK(x) do { InterlockedIncrement(&ntvdm_exe_test_assertions); if (!(x)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)
DWORD compat_console_window_modal(compat_console_endpoint *endpoint, BOOL acquire, DWORD count)
{
    (void)acquire;
    (void)count;
    if (endpoint) abort();
    return ERROR_SUCCESS;
}

/* Production executor ownership with real threadpool/continuation/provider.
 * Only broker/launcher boundaries are substituted here. */
static HANDLE ntvdm_exe_test_executor_started, ntvdm_exe_test_executor_release, ntvdm_exe_test_executor_retiring, ntvdm_exe_test_executor_retire_release;
static LONG ntvdm_exe_test_executor_freed, ntvdm_exe_test_executor_retired;
static BOOL ntvdm_exe_test_executor_hold_retirement;
static DWORD ntvdm_exe_test_executor_register_error;
/* Borrow the advertised events only until the two blocked callbacks retire. */
static HANDLE ntvdm_exe_test_ready[3];
DWORD ntvdm_exe_vm_host_register(ntvdm_exe_vm_host *host, uint64_t vm, uint64_t token,
    compat_vm_io *io, common_protocol_frontend_location *location)
{
    NTVDM_EXE_TEST_CHECK(host && token && io && compat_vm_io_ready(io));
    NTVDM_EXE_TEST_CHECK(vm > 0 && vm < 3);
    if (ntvdm_exe_test_executor_register_error) {
        if (ntvdm_exe_test_executor_register_error == ERROR_BROKEN_PIPE) {
            location->vm = vm;
            location->incarnation = token; host->id=*location;
        }
        return ntvdm_exe_test_executor_register_error;
    }
    ntvdm_exe_test_ready[vm] = compat_vm_io_ready(io);
    location->vm = vm; location->incarnation = token; host->id=*location;
    return 0;
}
DWORD ntvdm_exe_mvdm_vm_command_execute(compat_vm_continuation *request, compat_command_launch *launch,
    ntvdm_exe_vm_host *host, const common_protocol_frontend_location *location, DWORD *code)
{
    HANDLE waits[2] = {ntvdm_exe_test_executor_release, compat_vm_continuation_invalidated(request)};
    DWORD status;
    NTVDM_EXE_TEST_CHECK(host && host->id.incarnation==location->incarnation && launch && location->incarnation);
    NTVDM_EXE_TEST_CHECK(ReleaseSemaphore(ntvdm_exe_test_executor_started, 1, NULL));
    status = WaitForMultipleObjects(2, waits, FALSE, 10000);
    NTVDM_EXE_TEST_CHECK(status == WAIT_OBJECT_0 || status == WAIT_OBJECT_0 + 1);
    *code = (DWORD)location->vm;
    return status == WAIT_OBJECT_0 ? 0 : ERROR_OPERATION_ABORTED;
}
DWORD ntvdm_exe_vm_host_retire(ntvdm_exe_vm_host *host, const common_protocol_frontend_location *location)
{
    NTVDM_EXE_TEST_CHECK(host && host->id.incarnation==location->incarnation && location->incarnation);
    if (ntvdm_exe_test_executor_hold_retirement) {
        NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_executor_retiring));
        NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_executor_retire_release, 10000) == WAIT_OBJECT_0);
    }
    InterlockedIncrement(&ntvdm_exe_test_executor_retired);
    return 0;
}
void compat_command_launch_destroy(compat_command_launch *launch)
{ NTVDM_EXE_TEST_CHECK(launch == (compat_command_launch *)1); InterlockedIncrement(&ntvdm_exe_test_executor_freed); }
static DWORD WINAPI ntvdm_exe_test_close_executor(void *context)
{ return compat_vm_rundown_close(ntvdm_exe_mvdm_vm_executor_rundown(context)); }
static compat_vm_text *ntvdm_exe_test_executor_text(void)
{
    struct { compat_vm_text_header h; BYTE cells[4]; } frame = {
        {2, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A', 7, 'B', 7}};
    compat_vm_text *text;
    NTVDM_EXE_TEST_CHECK(!compat_vm_text_create(&frame, sizeof(frame), &text));
    return text;
}
static DWORD ntvdm_exe_test_executor_send_make(ntvdm_exe_mvdm_vm_executor *executor, uint32_t vm, uint64_t token)
{
    uint32_t bios[7] = {(uint32_t)token, (uint32_t)(token >> 32), 0x1e, 1, 0x1e61, 0, 0};
    memcpy(compat_vm_test_guest_memory, bios, sizeof(bios));
    return compat_vm_input_bios_key_bop(ntvdm_exe_mvdm_vm_executor_rundown(executor), vm, 0, sizeof(bios));
}

static void ntvdm_exe_test_open_events(void)
{
    ntvdm_exe_test_executor_freed = ntvdm_exe_test_executor_retired = 0;
    ntvdm_exe_test_executor_started = CreateSemaphoreW(NULL, 0, 2, NULL);
    ntvdm_exe_test_executor_release = CreateEventW(NULL, TRUE, FALSE, NULL);
    ntvdm_exe_test_executor_retiring = CreateEventW(NULL, TRUE, FALSE, NULL);
    ntvdm_exe_test_executor_retire_release = CreateEventW(NULL, TRUE, FALSE, NULL);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_started && ntvdm_exe_test_executor_release &&
        ntvdm_exe_test_executor_retiring && ntvdm_exe_test_executor_retire_release);
}

static void ntvdm_exe_test_close_events(void)
{
    NTVDM_EXE_TEST_CHECK(CloseHandle(ntvdm_exe_test_executor_started));
    NTVDM_EXE_TEST_CHECK(CloseHandle(ntvdm_exe_test_executor_release));
    NTVDM_EXE_TEST_CHECK(CloseHandle(ntvdm_exe_test_executor_retiring));
    NTVDM_EXE_TEST_CHECK(CloseHandle(ntvdm_exe_test_executor_retire_release));
}

static void ntvdm_exe_test_open_publication(BOOL manual)
{
    compat_vm_test_application_published = CreateEventW(NULL, manual, FALSE, NULL);
    NTVDM_EXE_TEST_CHECK(compat_vm_test_application_published);
}

static void ntvdm_exe_test_close_publication(void)
{
    NTVDM_EXE_TEST_CHECK(CloseHandle(compat_vm_test_application_published));
    compat_vm_test_application_published = NULL;
}

static void ntvdm_exe_test_executor_tests(void)
{
    ntvdm_exe_mvdm_vm_executor *executor;
    compat_vm_text *retained;
    uint64_t first, second, rejected;
    WORD irq;
    HANDLE closing;
    compat_vm_completion completion;
    ntvdm_exe_test_open_events();
    NTVDM_EXE_TEST_CHECK(!compat_vm_notification_open(&irq));
    NTVDM_EXE_TEST_CHECK(!compat_vm_wake_register(1, 100));
    NTVDM_EXE_TEST_CHECK(!compat_vm_wake_register(2, 101));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_create(&executor));
    retained = ntvdm_exe_test_executor_text();
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_vm_executor_submit(executor, 3, (compat_command_launch *)1,
        retained, &rejected) == ERROR_NOT_FOUND && !rejected);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
        ntvdm_exe_test_executor_text(), &first));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_executor_started, 10000) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
        retained, &rejected) == ERROR_BUSY && !rejected);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 2, (compat_command_launch *)1,
        ntvdm_exe_test_executor_text(), &second));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_executor_started, 10000) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_send_make(executor, 0, first) == ERROR_NOT_FOUND);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_send_make(executor, 2, first) == ERROR_NOT_FOUND);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_send_make(executor, 1, second) == ERROR_NOT_FOUND);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_ready[1], 0) == WAIT_TIMEOUT);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_ready[2], 0) == WAIT_TIMEOUT);
    NTVDM_EXE_TEST_CHECK(first != second && !ntvdm_exe_test_executor_send_make(executor, 1, first));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_ready[1], 0) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_ready[2], 0) == WAIT_TIMEOUT);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_executor_send_make(executor, 2, second));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_ready[2], 0) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_send_make(executor, 1, UINT64_MAX) == ERROR_NOT_FOUND);
    /* Close cancels both commands but cannot return before broker retirement
     * joins their callbacks. No timeout/sleep drives the production protocol. */
    ntvdm_exe_test_executor_hold_retirement = TRUE;
    closing = CreateThread(NULL, 0, ntvdm_exe_test_close_executor, executor, 0, NULL);
    NTVDM_EXE_TEST_CHECK(closing && WaitForSingleObject(ntvdm_exe_test_executor_retiring, 10000) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(closing, 0) == WAIT_TIMEOUT);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_send_make(executor, 1, first) == ERROR_OPERATION_ABORTED);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
        retained, &rejected) == ERROR_OPERATION_ABORTED && !rejected);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_executor_freed && !ntvdm_exe_test_executor_retired);
    NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_executor_retire_release));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(closing, 10000) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_freed == 2 && ntvdm_exe_test_executor_retired == 2);
    NTVDM_EXE_TEST_CHECK(compat_vm_continuation_consume(first, 1, &completion) == ERROR_NOT_FOUND);
    NTVDM_EXE_TEST_CHECK(compat_vm_continuation_consume(second, 2, &completion) == ERROR_NOT_FOUND);
    ntvdm_exe_mvdm_vm_executor_destroy(executor);
    compat_vm_text_destroy(retained); /* failed submissions did not consume it */
    NTVDM_EXE_TEST_CHECK(!compat_vm_notification_close());
    compat_vm_wake_reset();
    /* Normal task completion also closes input before retirement joins.
     * This case has neither executor close nor continuation cancellation. */
    NTVDM_EXE_TEST_CHECK(ResetEvent(ntvdm_exe_test_executor_retiring));
    NTVDM_EXE_TEST_CHECK(ResetEvent(ntvdm_exe_test_executor_retire_release));
    NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_executor_release));
    ntvdm_exe_test_open_publication(FALSE);
    NTVDM_EXE_TEST_CHECK(!compat_vm_notification_open(&irq));
    NTVDM_EXE_TEST_CHECK(!compat_vm_notification_ready());
    NTVDM_EXE_TEST_CHECK(!compat_vm_wake_register(1, 102));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_create(&executor));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
        ntvdm_exe_test_executor_text(), &first));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_executor_retiring, 10000) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(compat_vm_test_application_published, 0) == WAIT_TIMEOUT);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_send_make(executor, 1, first) == ERROR_OPERATION_ABORTED);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_send_make(executor, 2, first) == ERROR_NOT_FOUND);
    NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_executor_retire_release));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(compat_vm_test_application_published, 10000) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(!compat_vm_continuation_consume(first, 1, &completion));
    NTVDM_EXE_TEST_CHECK(!completion.error && completion.exit_code == 1);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_send_make(executor, 1, first) == ERROR_NOT_FOUND);
    ntvdm_exe_mvdm_vm_executor_destroy(executor);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_freed == 3 && ntvdm_exe_test_executor_retired == 3);
    ntvdm_exe_test_executor_hold_retirement = FALSE;
    NTVDM_EXE_TEST_CHECK(!compat_vm_notification_close());
    compat_vm_wake_reset();
    ntvdm_exe_test_close_publication();
    NTVDM_EXE_TEST_CHECK(CloseHandle(closing));
    ntvdm_exe_test_close_events();
}

static void ntvdm_exe_test_executor_registration_failure_tests(void)
{
    ntvdm_exe_mvdm_vm_executor *executor = (ntvdm_exe_mvdm_vm_executor *)1;
    compat_vm_completion completion;
    const DWORD errors[] = {ERROR_ACCESS_DENIED, ERROR_BROKEN_PIPE};
    LONG freed = ntvdm_exe_test_executor_freed, retired = ntvdm_exe_test_executor_retired;
    uint64_t token;
    unsigned i;
    WORD irq;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_vm_executor_create(NULL) == ERROR_INVALID_PARAMETER);
    for (i = 0; i < _countof(errors); ++i) {
        NTVDM_EXE_TEST_CHECK(!compat_vm_notification_open(&irq));
        NTVDM_EXE_TEST_CHECK(!compat_vm_notification_ready());
        NTVDM_EXE_TEST_CHECK(!compat_vm_wake_register(1, 501 + i));
        ntvdm_exe_test_open_publication(TRUE);
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_create(&executor));
        ntvdm_exe_test_executor_register_error = errors[i];
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
            ntvdm_exe_test_executor_text(), &token) && token);
        NTVDM_EXE_TEST_CHECK(WaitForSingleObject(compat_vm_test_application_published, 10000) == WAIT_OBJECT_0);
        NTVDM_EXE_TEST_CHECK(!compat_vm_continuation_consume(token, 1, &completion));
        NTVDM_EXE_TEST_CHECK(completion.error == errors[i] && !completion.exit_code);
        ntvdm_exe_mvdm_vm_executor_destroy(executor); /* Joins the completion producer. */
        NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_freed == freed + (LONG)i + 1);
        NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_retired == retired + (LONG)i); /* Only the partial registration needs rollback. */
        ntvdm_exe_test_executor_register_error = 0;
        NTVDM_EXE_TEST_CHECK(!compat_vm_notification_close());
        compat_vm_wake_reset();
        ntvdm_exe_test_close_publication();
    }
}

static void ntvdm_exe_test_executor_reuse_tests(void)
{
    ntvdm_exe_mvdm_vm_executor *executor;
    uint64_t old_token, new_token, peer, serial;
    compat_vm_completion completion;
    WORD irq;
    compat_console_io_input returned;
    compat_vm_wake_identity wake;
    ntvdm_exe_test_open_events();
    ntvdm_exe_test_open_publication(FALSE);
    NTVDM_EXE_TEST_CHECK(!compat_vm_notification_open(&irq));
    NTVDM_EXE_TEST_CHECK(!compat_vm_notification_ready());
    NTVDM_EXE_TEST_CHECK(!compat_vm_wake_register(1, 201));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_create(&executor));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
        ntvdm_exe_test_executor_text(), &old_token));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_executor_started, 10000) == WAIT_OBJECT_0);
    ntvdm_exe_test_executor_hold_retirement = TRUE;
    NTVDM_EXE_TEST_CHECK(!compat_vm_wake_retire(1, 201));
    compat_vm_continuation_retire(1, 201);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_executor_retiring, 10000) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(!compat_vm_wake_register(1, 202));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 1, (compat_command_launch *)1,
        ntvdm_exe_test_executor_text(), &new_token));
    NTVDM_EXE_TEST_CHECK(new_token != old_token);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_send_make(executor, 1, old_token) == ERROR_OPERATION_ABORTED);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_executor_started, 0) == WAIT_TIMEOUT);
    /* The old callback stays blocked. Only VM 2 may run and recover its key. */
    ntvdm_exe_test_executor_hold_retirement = FALSE;
    NTVDM_EXE_TEST_CHECK(!compat_vm_wake_register(2, 203));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_mvdm_vm_executor_submit(executor, 2, (compat_command_launch *)1, ntvdm_exe_test_executor_text(), &peer));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_executor_started, 10000) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_executor_send_make(executor, 2, peer));
    NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_executor_release));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(compat_vm_test_application_published, 10000) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(!compat_vm_wake_take(&wake) && wake.vm == 2 && wake.generation == 203);
    NTVDM_EXE_TEST_CHECK(!compat_vm_continuation_consume(peer, 2, &completion));
    NTVDM_EXE_TEST_CHECK(!completion.error && completion.exit_code == 2 && ntvdm_exe_test_executor_freed == 1 && ntvdm_exe_test_executor_retired == 1);
    compat_vm_test_lock();
    NTVDM_EXE_TEST_CHECK(!compat_vm_wake_read_input(2, 203, &returned, TRUE) && returned.event.key.character == 'a');
    NTVDM_EXE_TEST_CHECK(compat_vm_wake_read_input(2, 203, &returned, TRUE) == ERROR_NO_MORE_ITEMS);
    NTVDM_EXE_TEST_CHECK(!compat_vm_notification_snapshot(&serial));
    compat_vm_test_unlock();
    NTVDM_EXE_TEST_CHECK(!compat_vm_notification_acknowledge(serial));
    compat_vm_test_acknowledge();
    NTVDM_EXE_TEST_CHECK(ResetEvent(ntvdm_exe_test_executor_release));
    NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_executor_retire_release));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_executor_started, 10000) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_executor_send_make(executor, 1, new_token));
    NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_executor_release));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(compat_vm_test_application_published, 10000) == WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(compat_vm_continuation_consume(old_token, 1, &completion) == ERROR_NOT_FOUND);
    NTVDM_EXE_TEST_CHECK(!compat_vm_continuation_consume(new_token, 1, &completion));
    NTVDM_EXE_TEST_CHECK(!completion.error && completion.exit_code == 1);
    ntvdm_exe_mvdm_vm_executor_destroy(executor);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_executor_freed == 3 && ntvdm_exe_test_executor_retired == 3);
    NTVDM_EXE_TEST_CHECK(!compat_vm_notification_close());
    compat_vm_wake_reset();
    ntvdm_exe_test_close_publication();
    ntvdm_exe_test_close_events();
}

int main(void)
{
    compat_vm_test_start();
    ntvdm_exe_test_executor_tests();
    ntvdm_exe_test_executor_reuse_tests();
    ntvdm_exe_test_executor_registration_failure_tests();
    compat_vm_test_stop();
    printf("PASS %ld executor contract assertions\n", ntvdm_exe_test_assertions);
    return 0;
}
