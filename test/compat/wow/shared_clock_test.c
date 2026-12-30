#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static struct {
    PTP_TIMER_CALLBACK callback;
    void *context;
    DWORD now;
    BOOL armed, pending, fail_page, fail_timer;
    unsigned pages, errors;
} compat_wow_test_clock;

static PTP_TIMER compat_wow_test_create(PTP_TIMER_CALLBACK callback, void *context)
{
    if (compat_wow_test_clock.fail_timer) return NULL;
    if (!callback || !context || compat_wow_test_clock.callback) ++compat_wow_test_clock.errors;
    compat_wow_test_clock.callback = callback;
    compat_wow_test_clock.context = context;
    return (PTP_TIMER)&compat_wow_test_clock;
}

static void compat_wow_test_set(PTP_TIMER timer, const FILETIME *due, DWORD period, DWORD slack)
{
    if (timer != (PTP_TIMER)&compat_wow_test_clock || slack ||
        (due ? due->dwLowDateTime || due->dwHighDateTime || period != 16 : period != 0))
        ++compat_wow_test_clock.errors;
    compat_wow_test_clock.armed = due != NULL;
    if (due) compat_wow_test_clock.pending = TRUE;
}

static void compat_wow_test_drain(PTP_TIMER timer, BOOL cancel)
{
    if (timer != (PTP_TIMER)&compat_wow_test_clock || !cancel || compat_wow_test_clock.armed)
        ++compat_wow_test_clock.errors;
    compat_wow_test_clock.pending = FALSE;
}

static void compat_wow_test_close(PTP_TIMER timer)
{
    if (timer != (PTP_TIMER)&compat_wow_test_clock || compat_wow_test_clock.pending ||
        compat_wow_test_clock.armed || !compat_wow_test_clock.callback) ++compat_wow_test_clock.errors;
    compat_wow_test_clock.callback = NULL;
}

static void compat_wow_test_advance(DWORD milliseconds)
{
    compat_wow_test_clock.now += milliseconds;
    if (compat_wow_test_clock.armed)
        compat_wow_test_clock.callback(NULL, compat_wow_test_clock.context, (PTP_TIMER)&compat_wow_test_clock);
}

static void *compat_wow_test_allocate(SIZE_T size, DWORD flags, DWORD access)
{
    if (size != 4096 || flags != (MEM_COMMIT | MEM_RESERVE) || access != PAGE_READWRITE)
        ++compat_wow_test_clock.errors;
    if (compat_wow_test_clock.fail_page) return NULL;
    ++compat_wow_test_clock.pages;
    return calloc(1, size);
}

static void compat_wow_test_free(void *page, SIZE_T size, DWORD flags)
{
    if (size || flags != MEM_RELEASE || (compat_wow_test_clock.callback &&
        page == compat_wow_test_clock.context)) ++compat_wow_test_clock.errors;
    --compat_wow_test_clock.pages;
    free(page);
}

#define GetTickCount() compat_wow_test_clock.now
#define VirtualAlloc(address,size,flags,access) compat_wow_test_allocate(size,flags,access)
#define VirtualFree compat_wow_test_free
#define CreateThreadpoolTimer(callback,data,env) compat_wow_test_create(callback,data)
#define SetThreadpoolTimer compat_wow_test_set
#define WaitForThreadpoolTimerCallbacks compat_wow_test_drain
#define IsThreadpoolTimerSet(timer) compat_wow_test_clock.armed
#define CloseThreadpoolTimer compat_wow_test_close
#include "compat/wow/wow_shared_clock_interface.h"

#define COMPAT_WOW_TEST_CHECK(x) do { ++checks; if (!(x)) { \
    fprintf(stderr, "clock failure line=%u: %s\n", __LINE__, #x); return 1; } } while (0)

int main(void)
{
    compat_wow_shared_clock a = {0}, b = {0};
    unsigned checks = 0;
    uint32_t initial, stopped;
    compat_wow_test_clock.fail_page = TRUE;
    COMPAT_WOW_TEST_CHECK(!compat_wow_shared_clock_allocate(&a) && !a.page);
    compat_wow_test_clock.fail_page = FALSE;
    COMPAT_WOW_TEST_CHECK(!compat_wow_shared_clock_start(&a));
    compat_wow_shared_clock_stop(&a);
    compat_wow_shared_clock_dispose(&a);
    COMPAT_WOW_TEST_CHECK(compat_wow_shared_clock_allocate(&a));
    COMPAT_WOW_TEST_CHECK(a.page && a.page[1] == 0x01000000u);
    COMPAT_WOW_TEST_CHECK(!compat_wow_shared_clock_allocate(&a));
    COMPAT_WOW_TEST_CHECK(compat_wow_shared_clock_allocate(&b));
    COMPAT_WOW_TEST_CHECK(a.page != b.page);
    COMPAT_WOW_TEST_CHECK(compat_wow_shared_clock_start(&a));
    COMPAT_WOW_TEST_CHECK(!compat_wow_shared_clock_start(&a));
    COMPAT_WOW_TEST_CHECK(a.timer && IsThreadpoolTimerSet(a.timer));
    a.page[1] = 0;
    initial = a.page[0];
    compat_wow_test_advance(16);
    COMPAT_WOW_TEST_CHECK(a.page[0] == initial + 16 && a.page[1] == 0x01000000u);
    compat_wow_shared_clock_stop(&a);
    COMPAT_WOW_TEST_CHECK(a.timer && !IsThreadpoolTimerSet(a.timer) && a.page);
    COMPAT_WOW_TEST_CHECK(!compat_wow_shared_clock_start(&a));
    stopped = a.page[0]; compat_wow_test_advance(32);
    COMPAT_WOW_TEST_CHECK(a.page[0] == stopped && !compat_wow_test_clock.pending);
    compat_wow_shared_clock_stop(&a);
    /* The host page stays alive through the caller's guest-unmap phase. */
    COMPAT_WOW_TEST_CHECK(a.page[1] == 0x01000000u);
    compat_wow_shared_clock_dispose(&a);
    COMPAT_WOW_TEST_CHECK(!a.page && !a.timer);
    COMPAT_WOW_TEST_CHECK(b.page && !b.timer);
    /* Failure before the timer is allocated leaves just the mapped page. */
    compat_wow_test_clock.fail_timer = TRUE;
    COMPAT_WOW_TEST_CHECK(!compat_wow_shared_clock_start(&b));
    compat_wow_test_clock.fail_timer = FALSE;
    compat_wow_shared_clock_stop(&b);
    COMPAT_WOW_TEST_CHECK(b.page && !b.timer);
    compat_wow_shared_clock_dispose(&b);
    COMPAT_WOW_TEST_CHECK(!b.page && !b.timer);
    COMPAT_WOW_TEST_CHECK(compat_wow_shared_clock_allocate(&a));
    COMPAT_WOW_TEST_CHECK(compat_wow_shared_clock_start(&a));
    compat_wow_shared_clock_dispose(&a);
    COMPAT_WOW_TEST_CHECK(!a.page && !a.timer);
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_clock.pages && !compat_wow_test_clock.errors &&
        !compat_wow_test_clock.callback);
    printf("WOW_SHARED_CLOCK_PASS checks=%u\n", checks);
    return 0;
}
